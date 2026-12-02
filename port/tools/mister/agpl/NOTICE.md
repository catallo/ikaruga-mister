# MiSTer wrapper

This folder is a derived work, under the GNU Affero General Public License 3.0
(LICENSE), kept apart from the rest of the port.

- `wrapper/` builds MiSTer_IKARUGA from MiSTer-devel/Main_MiSTer (GPL 3) at
  3380931329b8acb442bd3d35a24d89f88641b7cf. `main-mister.patch` carries 3s-mister-arm's changes to
  fpga_io, input and user_io (child shutdown on core load, pad export, OSD trigger capture) and
  drops the OSD's core browser. `ikaruga_wrapper.cpp` is the Capcom vs. SNK 2 port's `cvs2_wrapper.cpp` (gibletto's cvs2-naomi-dc), itself a
  cut-down version of 3s-mister-arm's thirdsarm_wrapper.cpp, with this game's options for the OSD;
  `ikaruga_joy_shm.h` is 3s-mister-arm's mister_joy_shm.h renamed, with the options' fields. The patch also adds
  the options' entries among the core's (user_io), and the scaling put on again (video).
