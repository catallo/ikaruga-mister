/* loader.c: loading a bank, from a table of files (LoadEntry): its models (a binary of Ninja's chunks: the
   model, its texture list and motions; then the textures, by name or from a PVM), its sprite sets and their
   textures. At once, or in the background by a task, a step a frame. The game has this in disc.c's source
   file (8C07EA6C on; its strings follow disc.c's in one pool) */
#include "sdk.h"
#include <stdio.h>
#include <string.h>
#include <Njutil.h>
#include "task.h"
#define banks banks_as_model    /* model.h's Bank lacks the loader's fields: banks is a BankL[16] here */
#include "disc.h"
#include "loader.h"
#undef banks

extern BankL banks[16];

/* 8C074D0C is sprintf (_fmtout into its first argument); names_sdk.tsv has it as sscanf */
#define sprintf_ sscanf

extern void FUN_8c080754(char *msg);       /* prints the message and stops there */

/* 8C07EA6C: a model entry, a part a call in the background: its file, its chunks, then its textures (each by its
   own name, or from the entry's PVM). 0 done, 1 not yet, -1 failed (w->msg says why) */
Sint32 bank_load_model(BankLoad *w)
{
    ModelEntry *m;
    char *name, *pvm;
    Sint8 *buf, *pvmbuf;
    Uint32 pos, type;
    NJS_MOTION *motions[32];
    void *chunk;
    Sint32 r;
    Uint8 n, i;

    m = w->model;
    name = w->entry->name;
    pvm = w->entry->name2;
    switch (w->sub) {
    case 0:
        w->sub++;
    case 1:
        if (w->async) {
            r = disc_read_start(name);
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", name);
                return -1;
            }
            if (r > 0) return 1;
        }
        w->sub++;
    case 2:
        if (w->async == 0) {
            buf = disc_read(name, 0);
            if (buf == 0) {
                sprintf_(w->msg, "%s:read err", name);
                return -1;
            }
        } else {
            r = disc_read_busy();
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", name);
                return -1;
            }
            if (r > 0) return 1;
            buf = disc_read_end(0);
        }
        w->sub++;
    case 3:
        n = 0;
        pos = 0;
        while ((chunk = nuReadBinary(buf, &pos, &type)) != 0) {
            switch (type) {
            case 'NJIN':
            case 'NJBM':
            case 'NJCA':
                break;
            case 'NJCM':
                m->object = chunk;
                break;
            case 'NLIM':
            case 'NJLI':
                break;
            case 'NJTL':
                m->tex[0] = m->tex[1] = chunk;
                break;
            case 'NMDM':
                motions[n++] = chunk;
                break;
            case 'NSSM':
                break;
            }
        }
        m->unk_0c = n;
        if (n != 0) {
            m->motions = syMalloc(n << 2);
            if (m->motions != 0) {
                for (i = 0; i < n; i++)
                    m->motions[i] = motions[i];
            }
        }
        if (m->tex[0] != 0) {
            if (pvm == 0)
                w->sub = 4;
            else
                w->sub = 5;
        }
        syFree(buf);
    }
    if (m->tex[0] == 0) goto done;
    switch (w->sub) {
    case 4:
        if (w->async == 0) {
            if (nuLoadTexture(m->tex[0]) < 0) {
                sprintf_(w->msg, "pvr read err");
                return -1;
            }
        } else {
            tex_req_busy = 1;
            r = nuLoadTextureReq(m->tex[0]);
            if (r == -1) {
                sprintf_(w->msg, "pvr read err");
                return -1;
            }
            if (r == 0) return 1;
            if (r == 1) tex_req_busy = 0;
        }
        break;
    case 5:
        if (w->async) {
            r = disc_read_start(pvm);
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", pvm);
                return -1;
            }
            if (r > 0) return 1;
        }
        w->sub++;
    case 6:
        if (w->async == 0) {
            pvmbuf = disc_read(pvm, 0);
            if (pvmbuf == 0) {
                sprintf_(w->msg, "%s:read err", pvm);
                return -1;
            }
        } else {
            r = disc_read_busy();
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", pvm);
                return -1;
            }
            if (r > 0) return 1;
            pvmbuf = disc_read_end(0);
        }
        w->sub++;
    case 7:
        if (nuLoadTexturePvmMemory(pvmbuf, m->tex[0]) < 0) {
            sprintf_(w->msg, "%s:set err", pvm);
            return -1;
        }
        syFree(pvmbuf);
    }
done:
    w->sub = 0;
    return 0;
}

/* 8C07EF20: a sprite set entry: its file (offsets made pointers), and its first texture's number. 0 done, 1 not
   yet, -1 failed */
Sint32 bank_load_sprite(BankLoad *w)
{
    SpriteData *data;
    Sint32 r;

    switch (w->sub) {
    case 0:
        if (w->entry->name == 0) {
            data = 0;
            break;
        }
        w->sub++;
    case 1:
        if (w->async) {
            r = disc_read_start(w->entry->name);
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", w->entry->name);
                return -1;
            }
            if (r > 0) return 1;
        }
        w->sub++;
    case 2:
        if (w->async == 0) {
            data = disc_read(w->entry->name, 0);
        } else {
            r = disc_read_busy();
            if (r < 0) {
                sprintf_(w->msg, "%s:read err", w->entry->name);
                return -1;
            }
            if (r > 0) return 1;
            data = disc_read_end(0);
        }
        w->sub++;
    case 3:
        data->quads = (NJS_TEXTURE_VTX *)((Uint32)data->quads + (Uint32)data);
    }
    w->sprite->texnum = w->texnum;
    w->sprite->data = data;
    w->sub = 0;
    return 0;
}

/* 8C07F010: a step of loading a bank: waits for the loader to be free, does the entries (calling the bank's
   routine after each when not in the background), then loads the sprite sets' textures. 0 done, 1 not yet, -1
   failed (w->msg says why) */
Sint32 bank_load_step(BankLoad *w)
{
    Sint32 bank, kind, r;
    Uint32 n;
    Uint8 count, first;

    bank = w->bank;
    switch (w->step) {
    case 0:
        if (bank_busy) return 1;
        bank_busy = 1;
        banks[bank].state = 2;
        w->step++;
    case 1:
        while ((kind = w->entry->kind & 0xF) != LOAD_END) {
            switch (kind) {
            case LOAD_MODEL:
            case LOAD_MODEL2:
                r = bank_load_model(w);
                if (r < 0) return -1;
                if (r != 0) return 1;
                if (kind == LOAD_MODEL2) {
                    n = w->model->tex[0]->nbTexture >> 1;
                    w->model->tex[1] = syMalloc(sizeof(NJS_TEXLIST));
                    w->model->tex[1]->textures = w->model->tex[0]->textures + n;
                    w->model->tex[1]->nbTexture = n;
                }
                w->model++;
                break;
            case LOAD_SPRITES:
            case LOAD_SPRITESN:
                r = bank_load_sprite(w);
                if (r < 0) return -1;
                if (r != 0) return 1;
                if (kind == LOAD_SPRITESN) {
                    count = w->entry->kind >> 16;
                    first = w->entry->kind >> 24;
                    for (; count != 0; count--, first++) {
                        njSetTextureName(w->texname, w->entry->name2, first * 0x4000000 | w->gindex, 0x1000000);
                        w->texname++;
                        w->texnum++;
                    }
                } else {
                    njSetTextureName(w->texname, w->entry->name2, w->gindex, 0x800000);
                    w->texname++;
                    w->texnum++;
                }
                w->sprite++;
                w->gindex++;
                break;
            case LOAD_DIR:
                disc_dir_set((Uint32)w->entry->name);
                break;
            }
            banks[bank].done++;
            if (w->async == 0 && banks[bank].owner != 0)
                ((void (*)(void))banks[bank].owner)();
            w->entry++;
        }
        w->step++;
    case 2:
        if (banks[bank].nsprites != 0) {
            if (w->async == 0) {
                nuLoadTexture(&banks[bank].texlist);
            } else {
                r = nuLoadTextureReq(&banks[bank].texlist);
                tex_req_busy = 1;
                if (r == -1) {
                    sprintf_(w->msg, "sprite pvr set err");
                    return -1;
                }
                if (r == 0) return 1;
                if (r == 1) tex_req_busy = 0;
            }
        }
        banks[bank].state = 0;
        bank_busy = 0;
    }
    return 0;
}

/* 8C07F2C4: the task that loads a bank in the background: a step a frame; ends when done, stops the game on an
   error */
void bank_load_task(void *work)
{
    Sint32 r;

    r = bank_load_step(work);
    if (r == 0)
        task_end(work);
    else if (r < 0)
        FUN_8c080754(((BankLoad *)work)->msg);
}

/* 8C07F2FC: mode_start: gives up whatever is being read */
void bank_load_cancel(void)
{
    disc_read_cancel();
    if (tex_req_busy) {
        nuLoadTextureReqStop();
        tex_req_busy = 0;
        gdFsReMount();
    }
    bank_busy = 0;
}

/* 8C07F340: loads bank n from a table of files (unless it has that name already; another bank there is freed):
   makes its lists, then loads it at once (callback, if not 0, called after each entry), or starts a task that
   does it in the background (async). -1: no memory */
Sint32 bank_load(const char *name, Sint32 bank, LoadEntry *table, Sint32 async, void (*callback)(void))
{
    char msg[0x20];
    LoadEntry *e;
    char *p;
    Uint32 kind;
    Uint32 nmodels, nsets, ntex, i;
    Uint8 n;
    ModelEntry *models;
    SpriteSet *sprites;
    NJS_TEXNAME *texnames;
    BankLoad *w;
    Sint32 r;

    if (banks[bank].state > 0) {
        sprintf_(msg, "w read request @ bank %d", bank);
        FUN_8c080754(msg);
    }
    if (banks[bank].state == 0) {
        if (strcmp(name, banks[bank].name) == 0) return 0;
        bank_free(bank);
    }
    p = banks[bank].name;
    while (*name != 0)
        *p++ = *name++;
    *p = 0;
    nmodels = nsets = ntex = 0;
    n = 0;
    for (e = table; (kind = e->kind & 0xF) != LOAD_END; e++, n++) {
        if (kind < 4) {
            if (kind < 2) {
                nmodels++;
            } else {
                nsets++;
                if (kind == LOAD_SPRITESN)
                    ntex += (Uint8)(e->kind >> 16);
                else
                    ntex++;
            }
        }
    }
    if (nmodels != 0) {
        banks[bank].nmodels = nmodels;
        models = syMalloc(nmodels * sizeof(ModelEntry));
        banks[bank].models = models;
        if (models == 0) return -1;
        for (i = 0; i < nmodels; i++) {
            models[i].tex[1] = 0;
            models[i].tex[0] = 0;
            models[i].object = 0;
            models[i].unk_0c = 0;
            models[i].motions = 0;
        }
    }
    if (nsets != 0) {
        banks[bank].texlist.nbTexture = ntex;
        banks[bank].nsprites = nsets;
        texnames = syMalloc(ntex * sizeof(NJS_TEXNAME));
        banks[bank].texlist.textures = texnames;
        if (texnames == 0) return -1;
        sprites = syMalloc(nsets * sizeof(SpriteSet));
        banks[bank].sprites = sprites;
        if (sprites == 0) return -1;
        for (i = 0; i < nsets; i++) {
            sprites[i].texnum = 0;
            sprites[i].data = 0;
        }
    }
    banks[bank].state = 1;
    banks[bank].done = 0;
    banks[bank].entries = n;
    if (async == 0) {
        w = syMalloc(sizeof(BankLoad));
        banks[bank].owner = callback;
    } else {
        w = task_create(bank_load_task, 0, sizeof(BankLoad), 0);
        banks[bank].owner = w;
    }
    if (w == 0) return -1;
    w->bank = bank;
    w->entry = table;
    w->model = models;
    w->sprite = sprites;
    w->texnum = 0;
    w->texname = texnames;
    w->gindex = bank << 8;
    w->step = 0;
    w->sub = 0;
    w->async = async;
    if (async == 0) {
        while ((r = bank_load_step(w)) != 0) {
            if (r < 0)
                FUN_8c080754(w->msg);
        }
        syFree(w);
    }
    return 0;
}

/* 8C07F640: loads a bank at once (screen_init: SYSDAT, the font) */
Sint32 bank_load_now(const char *name, Sint32 bank, LoadEntry *table)
{
    return bank_load(name, bank, table, 0, 0);
}

/* 8C07F658: loads a bank at once, calling callback after each entry */
Sint32 bank_load_now_cb(const char *name, Sint32 bank, LoadEntry *table, void (*callback)(void))
{
    return bank_load(name, bank, table, 0, callback);
}

/* 8C07F670: loads a bank in the background */
Sint32 bank_load_bg(const char *name, Sint32 bank, LoadEntry *table)
{
    return bank_load(name, bank, table, 1, 0);
}

/* 8C07F688: loads a bank in the background or not (the stage scripts' form: async first) */
Sint32 bank_load_ex(Uint8 async, const char *name, Sint32 bank, LoadEntry *table)
{
    return bank_load(name, bank, table, async, 0);
}

/* 8C07F6A8: bank n's state: -1 empty, 0 loaded, 1 waiting, 2 loading */
Sint8 bank_state(Sint32 n)
{
    return banks[n].state;
}

/* 8C07F6BC: frees bank n: its models' motions, objects and textures, its sprite sets and their textures; then
   empties its entry */
void bank_free(Sint32 n)
{
    Uint32 i;
    Uint32 j;
    ModelEntry *m;
    SpriteSet *s;
    Uint32 nsets;
    Uint32 nmodels;

    m = banks[n].models;
    if (m != 0) {
        nmodels = banks[n].nmodels;
        for (i = 0; i < nmodels; i++, m++) {
            if (m->unk_0c != 0) {
                for (j = 0; j < m->unk_0c; j++)
                    syFree(m->motions[j]);
                syFree(m->motions);
            }
            if (m->object != 0)
                syFree(m->object);
            if (m->tex[0] != 0) {
                njReleaseTexture(m->tex[0]);
                syFree(m->tex[0]);
                if (m->tex[1] != m->tex[0])
                    syFree(m->tex[1]);
            }
        }
        syFree(banks[n].models);
    }
    s = banks[n].sprites;
    if (s != 0) {
        nsets = banks[n].nsprites;
        for (i = 0; i < nsets; i++) {
            if (s[i].data != 0)
                syFree(s[i].data);
        }
        syFree(banks[n].sprites);
        njReleaseTexture(&banks[n].texlist);
        syFree(banks[n].texlist.textures);
    }
    dataset_clear(n);
}
