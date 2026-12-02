-- snaps.lua: save a snapshot every EVERY frames (env SNAP_EVERY, default 600) and quit at SNAP_END
local every = tonumber(os.getenv('SNAP_EVERY') or '600'); local stop = tonumber(os.getenv('SNAP_END') or '3600')
local f = 0
emu.register_frame_done(function()
  f = f + 1
  if f % every == 0 then manager.machine.video:snapshot() end
  if f >= stop then manager.machine:exit() end
end)
