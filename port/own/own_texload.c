/* own_texload.c: the port's own texture loaders (OWNLIB_PLAN.md), in place of the utility library's nu_texture.c,
   nu_texreq.c, nu_texbuf.c and nu_texfile.c: a texture list's files read from the disc (all at once, or a piece a
   call so that a frame is not held up), a list from a PVM file in memory, a palette file. own_tex.c keeps what they
   load.

   A texture's file (.PVR) is chunks of a four-letter tag and a size: GBIX with the global index, then PVRT with eight
   bytes of header (the type word, the width and the height) and the texture's bytes. A PVM is a PVMH chunk that lists
   its textures, then a PVRT chunk for each.

   Not written, because the game has none: the list entries that are in memory, on a surface or in the system's area
   (the attribute's type bits), the ones that continue the entry before them, and a palette inside a PVM. They are
   counted in own_tex_undone, and such a load fails. */
#include "sdk.h"
#include "own_tex.h"

#define NONE 0xFFFFFFFFu
#define TAG(a, b, c, d) ((Uint32)(a) | (Uint32)(b) << 8 | (Uint32)(c) << 16 | (Uint32)(d) << 24)
#define SECTOR 2048

/* the buffer the files are read through, which the game gives (nuInitTextureBuffer): whole sectors of it */
static Sint8 *buffer;
static Sint32 buffer_sectors;

/* the file being read */
static struct {
    GDFS file;
    Sint32 left;            /* its sectors not yet read */
    Uint32 from;            /* the bytes of the texture already put in its room */
    NJS_TEXMANAGE *name;
} load;
static Sint32 turn;         /* nuLoadTextureReq: the list's texture to load next */

void nuInitTextureBuffer(Sint8 *buf, Int size)
{
    buffer = buf;
    buffer_sectors = size > 0 ? size / SECTOR : 0;
}

/* the header of a texture's bytes: the global index when there is one (NONE otherwise), the eight bytes of the PVRT
   chunk's header; the texture's bytes are after it. 0 when it is no texture */
static const Sint8 *header(const Sint8 *p, Uint32 *index, NJS_PVRHEADERDATA *head)
{
    const Uint32 *w = (const Uint32 *)p;

    *index = NONE;
    while (w[0] == TAG('G', 'B', 'I', 'X')) {
        *index = w[2];
        w = (const Uint32 *)((const Sint8 *)(w + 2) + (w[1] & ~3u));
    }
    if (w[0] != TAG('P', 'V', 'R', 'T')) return 0;
    head->nTextureType = w[2];
    head->nWidth = (Uint16)w[3];
    head->nHeight = (Uint16)(w[3] >> 16);
    return (const Sint8 *)(w + 4);
}

/* what a list's entry says before it is loaded: the global index to load it under (NONE: its file's) and its
   palette bank. 0 for an entry that continues the one before it */
static int wanted(const NJS_TEXLIST *list, Sint32 n, Uint32 *index, Uint32 *bank)
{
    const NJS_TEXNAME *t = &list->textures[n];

    if ((t->attr & NJD_TEXATTR_TEXCONTINUE) && n > 0) {
        own_tex_undone++;
        return 0;
    }
    if (t->attr & NJD_TEXATTR_GLOBALINDEX) {
        *index = t->texaddr;
        *bank = NONE;
    } else {
        *index = t->attr & NJD_TEXATTR_PALGLOBALINDEX ? t->texaddr & NJD_TEXPALGLOBAL_MASK : NONE;
        *bank = (t->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
    }
    return 1;
}

/* the file's next sectors, as many as the buffer holds, read and put in the texture's room */
static void file_piece(const Sint8 *bytes, Sint32 sectors)
{
    Uint32 n = (Uint32)(buffer + sectors * SECTOR - bytes);

    own_tex_fill(load.name, bytes, load.from, n);
    load.from += n;
}

static Sint32 file_read(void)
{
    Sint32 sectors = load.left < buffer_sectors ? load.left : buffer_sectors;

    load.left -= sectors;
    return gdFsRead(load.file, sectors, buffer) == 0 ? sectors : -1;
}

static void file_close(void)
{
    gdFsClose(load.file);
    load.file = 0;
}

/* texture n of the list from its file (its name, with .PVR unless it ends so): the file's first piece is read and the
   texture entered. OWN_TEX_FRESH leaves the file open, with load.left sectors of it still to come (file_more) */
static Sint32 file_begin(NJS_TEXLIST *list, Sint32 n)
{
    const char *given = (const char *)list->textures[n].filename;
    char path[64];
    Uint32 index, in_file, bank, i, len;
    NJS_PVRHEADERDATA head;
    const Sint8 *bytes;
    Sint32 sectors, how;

    if ((list->textures[n].attr & NJD_TEXATTR_READTYPE_MASK) != NJD_TEXATTR_TYPE_FILE) {
        own_tex_undone++;       /* in memory, on a surface, in the system's area */
        return OWN_TEX_FAILED;
    }
    if (!wanted(list, n, &index, &bank)) return OWN_TEX_FAILED;
    for (len = 0; given[len] != 0 && len < sizeof path - 5; len++) path[len] = given[len];
    path[len] = 0;
    for (i = 0; i < 4 && len >= 4; i++) {       /* ends with .PVR, in either case? */
        char c = path[len - 4 + i];

        if ((c >= 'a' && c <= 'z' ? c - 32 : c) != ".PVR"[i]) break;
    }
    if (i < 4) path[len] = '.', path[len + 1] = 'P', path[len + 2] = 'V', path[len + 3] = 'R', path[len + 4] = 0;

    load.file = gdFsOpen(path, 0);
    if (load.file == 0) return OWN_TEX_FAILED;
    gdFsGetFileSctSize(load.file, &load.left);
    load.from = 0;
    sectors = buffer_sectors > 0 ? file_read() : -1;
    bytes = sectors > 0 ? header(buffer, &in_file, &head) : 0;
    how = bytes != 0 ? own_tex_enter(list, n, index != NONE ? index : in_file, bank, &head, &load.name) : OWN_TEX_FAILED;
    if (how == OWN_TEX_FRESH) file_piece(bytes, sectors);
    else file_close();
    return how;
}

/* the open file's next piece; -1 when it cannot be read */
static Sint32 file_more(void)
{
    Sint32 sectors = file_read();

    if (sectors < 0) return -1;
    file_piece(buffer, sectors);
    return 0;
}

/* every texture of the list loaded, each file read to its end; -1 when one fails */
Sint32 nuLoadTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;

    if (texlist->nbTexture == 0) return -1;
    for (i = 0; i < texlist->nbTexture; i++) {
        Sint32 how = file_begin(texlist, (Sint32)i);

        if (how == OWN_TEX_FAILED) return -1;
        if (how == OWN_TEX_SHARED) continue;
        while (load.left > 0 && how == OWN_TEX_FRESH)
            if (file_more() < 0) how = OWN_TEX_FAILED;
        file_close();
        if (how == OWN_TEX_FAILED) {
            own_tex_leave(texlist, (Sint32)i);
            return -1;
        }
    }
    return 1;
}

/* the list's textures loaded over many calls: each call reads one piece of one file (the buffer's sectors: most
   textures are one piece). 0 while there is more to load, 1 when the last texture is in, -1 when one fails */
Sint32 nuLoadTextureReq(NJS_TEXLIST *texlist)
{
    if (load.file != 0) {
        if (file_more() < 0) {
            file_close();
            own_tex_leave(texlist, turn);
            turn = 0;
            return -1;
        }
    } else if (file_begin(texlist, turn) == OWN_TEX_FAILED) {
        turn = 0;
        return -1;
    }
    if (load.file != 0) {
        if (load.left > 0) return 0;
        file_close();
    }
    if ((Uint32)turn >= texlist->nbTexture - 1) {
        turn = 0;
        return 1;
    }
    turn++;
    return 0;
}

/* the load nuLoadTextureReq has under way is given up: the next call starts a list from its first texture */
Sint32 nuLoadTextureReqStop(void)
{
    if (load.file != 0) file_close();
    turn = 0;
    return 1;
}

/* a list from a PVM file in memory. Its PVMH chunk has, for each texture, an entry of the fields the chunk's flags
   name: the texture's number among the PVRT chunks that follow (always), its name (28 bytes), its format and its size
   (2 bytes each), its global index. The entries fill the list's (the number into the attribute's low half, the name,
   the global index unless the list's entry has one), then each PVRT chunk is entered and its bytes put in their room.
   1, or -1 when it is no PVM or a texture cannot be entered */
Sint32 nuLoadTexturePvmMemory(Sint8 *pTexture, NJS_TEXLIST *texlist)
{
    enum { HAS_NAME = 1, HAS_FORMAT = 2, HAS_SIZE = 4, HAS_INDEX = 8, INDEX_OF_PALETTE = 0x400 };
    const Uint32 *pvmh = (const Uint32 *)pTexture;
    const Uint8 *e;
    const Sint8 *p;
    Uint32 flags, i, j, count, step;

    if (pTexture == 0 || pvmh[0] != TAG('P', 'V', 'M', 'H')) return -1;
    flags = pvmh[2] & 0xFFFF;
    count = (Uint32)(Sint32)(Sint16)(pvmh[2] >> 16);
    texlist->nbTexture = count;
    step = (flags & HAS_NAME ? 30 : 2) + (flags & HAS_FORMAT ? 2 : 0) + (flags & HAS_SIZE ? 2 : 0)
         + (flags & HAS_INDEX ? 4 : 0) + (flags & INDEX_OF_PALETTE ? 2 : 0);
    e = (const Uint8 *)pTexture + 12;
    for (i = 0; i < count; i++, e += step) {
        NJS_TEXNAME *t = &texlist->textures[i];
        const Uint8 *q = e + 2;

        t->attr = (t->attr & 0xFFFF0000) | e[0] | e[1] << 8;
        if (flags & HAS_NAME) {
            char *name = (char *)t->filename;

            for (j = 0; q[j] != 0; j++) name[j] = (char)q[j];
            q += 28;
        }
        q += (flags & HAS_FORMAT ? 2 : 0) + (flags & HAS_SIZE ? 2 : 0);
        if ((flags & HAS_INDEX) && !(t->attr & (NJD_TEXATTR_GLOBALINDEX | NJD_TEXATTR_PALGLOBALINDEX))) {
            t->texaddr = q[0] | q[1] << 8 | q[2] << 16 | (Uint32)q[3] << 24;
            t->attr |= flags & INDEX_OF_PALETTE ? NJD_TEXATTR_PALGLOBALINDEX : NJD_TEXATTR_GLOBALINDEX;
        }
    }

    /* the chunks: the ones before the first texture are passed over by their size */
    p = pTexture + pvmh[1] + 8;
    while (((const Uint32 *)p)[0] != TAG('P', 'V', 'R', 'T')) {
        if (((const Uint32 *)p)[0] == TAG('P', 'V', 'P', 'L')) own_tex_undone++;
        p += 8 + ((const Uint32 *)p)[1];
    }
    for (i = 0; i < count; i++) {
        const Uint32 *chunk = (const Uint32 *)p;
        NJS_PVRHEADERDATA head;
        NJS_TEXMANAGE *name;
        Uint32 index, bank;
        Sint32 how;

        for (j = 0; j < count && (texlist->textures[j].attr & 0xFFFF) != i; j++) ;
        if (j == count || chunk[0] != TAG('P', 'V', 'R', 'T') || !wanted(texlist, (Sint32)j, &index, &bank)) return -1;
        head.nTextureType = chunk[2];
        head.nWidth = (Uint16)chunk[3];
        head.nHeight = (Uint16)(chunk[3] >> 16);
        p += 8 + chunk[1];
        how = own_tex_enter(texlist, (Sint32)j, index, bank, &head, &name);
        if (how == OWN_TEX_FAILED) return -1;
        if (how == OWN_TEX_FRESH) own_tex_fill(name, (const Sint8 *)(chunk + 4), 0, chunk[1] - 8);
    }
    return 1;
}

/* a palette file read whole through the buffer, into pl (own_tex.c's njLoadPaletteData); -1 when it is not there, is
   larger than the buffer, or is no palette */
Sint32 nuLoadPaletteFile(const char *filename, NJS_TEXPALETTE *pl)
{
    GDFS file = gdFsOpen(filename, 0);
    Sint32 sectors, read;

    if (file == 0) return -1;
    gdFsGetFileSctSize(file, &sectors);
    read = sectors <= buffer_sectors && gdFsRead(file, sectors, buffer) == 0;
    gdFsClose(file);
    return read ? njLoadPaletteData(buffer, pl) : -1;
}
