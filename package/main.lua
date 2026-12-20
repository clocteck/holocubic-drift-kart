-- Drift Kart · HoloCubic controller bridge
local dir = assert(app.current().entry:match("^(.*/)[^/]+$"))
local game = require(dir.."modules/s3kart.so")
local savepath = dir.."garage.dat"
local saved = ""
local timer = tmr.create()
local closed, active, native = false, false, false
local screen, connected = 0, false
local volume,volumeAt = 40,0
local oldButtons, stick, pulses, direction, untilMs = 0, 0, 0, 0, 0
local UP,DOWN,LEFT,RIGHT,A,B,X,Y,START = 1,2,4,8,16,32,64,128,8192
-- Use the launcher's language preference once per launch. The embedded
-- Chinese glyphs also work on devices without an SD font pack.
local function useEnglish()
  local ok, settings = pcall(function()
    local codec = json or sjson
    if codec and codec.decode then
      return codec.decode(file.getcontents("/sd/apps/settings.json"))
    end
  end)
  if not ok or type(settings) ~= "table" then return 0 end
  local tag = settings.language or settings.locale or settings.lang
  if type(tag) ~= "string" then return 0 end
  tag = tag:lower():gsub("_", "-"):match("^%s*(.-)%s*$")
  if tag == "" or tag == "zh" or tag:match("^zh%-") then return 0 end
  return 1
end
local function restore()
  saved = file.getcontents(savepath) or ""
  local i = 0
  for value in saved:gmatch("%d+") do
    if i == 14 then break end
    if #value <= 7 then game.restore(i,tonumber(value)) end
    i = i+1
  end
end
local function save()
  local t = {}
  for i=0,13 do t[i+1]=tostring(game.save(i)) end
  local now = table.concat(t," ")
  if now~=saved and file.putcontents(savepath,now) then saved=now end
end
local function quit()
  if closed then return end
  closed = true
  timer:unregister()
  if native then pcall(key.off) pcall(app.set_home_exit,true) end
  if active then pcall(save) end
  app.exit()
end
local function onKey(code,event)
  if closed then return end
  if code==key.HOME then
    if event==key.LONG_START then return quit() end
    if event==key.SHORT then pulses=pulses | (screen==5 and Y or A) end
    return
  end
  local up = code==key.UP
  if up or code==key.DOWN then
    if screen==5 then
      if event==key.START or event==key.LONG_START or event==key.LONG_REPEAT then
        direction=(up and LEFT or RIGHT) | ((event~=key.START) and X or 0)
        untilMs=millis()+(event==key.START and 900 or 300)
      elseif event==key.SHORT or event==key.LONG_END then
        direction=0
      end
    elseif event==key.SHORT then
      if screen==1 or screen==2 then pulses=pulses | (up and LEFT or RIGHT)
      else pulses=pulses | (up and UP or DOWN) end
    elseif event==key.LONG_START then
      pulses=pulses | (screen==1 and (up and UP or DOWN) or screen==2 and X or B)
    end
  elseif event==key.SHORT then
    if code==key.LEFT then pulses=pulses | (screen==5 and START or B)
    elseif code==key.RIGHT then pulses=pulses | A end
  end
end
local function axis(value,old)
  if value>16000 then return 1 end
  if value< -16000 then return -1 end
  return math.abs(value)<8500 and 0 or old
end
local function tick()
  if closed then return end
  if (app.exiting and app.exiting()) or not game.running() then return quit() end
  local s = controller and controller.state and controller.state("ble-main")
  local live = type(s)=="table" and s.connected~=false
  if not live then s={} end
  if connected and not live then pulses=pulses | 65536 end
  connected=live
  -- The host publishes triggers separately. Stick clicks are not pedals.
  local b = (s.buttons or 0) & ~(1024|2048)
  if (s.lt or 0)>9500 then b=b|1024 end
  if (s.rt or 0)>9500 then b=b|2048 end
  if b & (4096 | 32768) ~= 0 then return quit() end
  local lx,ly = s.lx or 0,s.ly or 0
  local nx = axis(lx, (stick&4~=0 and -1 or stick&8~=0 and 1 or 0))
  local ny = axis(ly, (stick&2~=0 and -1 or stick&1~=0 and 1 or 0))
  stick = (nx<0 and LEFT or nx>0 and RIGHT or 0) | (ny<0 and DOWN or ny>0 and UP or 0)
  local steer = math.abs(lx)<5300 and 0 or math.floor((math.abs(lx)-5300)*1000/27467)*(lx<0 and -1 or 1)
  if screen~=5 then b=b|stick end
  if not live and native and screen==5 then
    if millis()>untilMs then direction=0 end
    b=b|A|direction
  end
  local press = (b & ~oldButtons) | pulses
  oldButtons,pulses=b,0
  local now=millis()
  if sys.getvolume and now>=volumeAt then
    volume=sys.getvolume() or volume
    volumeAt=now+200
  end
  local nextScreen=game.input(b,press,steer,live and 1 or 0,volume)
  if nextScreen~=screen then
    screen=nextScreen
    if screen==4 or screen==7 or screen==0 then pcall(save) end
    if screen~=5 then direction=0 end
  end
end
pcall(restore)
local ok,err=game.start(dir.."sfx.pcm",useEnglish())
if not ok then print("Drift Kart",err) app.exit() return end
active=true
if key and key.on and key.HOME and app.set_home_exit then
  key.on(onKey)
  native=app.set_home_exit(false)==true
  if not native then key.off() end
end
timer:alarm(16,tmr.ALARM_AUTO,function()
  local success,why=pcall(tick)
  if not success then print("Drift Kart",why) quit() end
end)
