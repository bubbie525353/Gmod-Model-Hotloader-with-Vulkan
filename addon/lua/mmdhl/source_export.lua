-- Server only. mmdhl_export_source_model: writes an imported character as a standalone addon in
-- garrysmod/addons (ragdoll, playermodel with hands, friendly and enemy NPC) that needs neither this
-- addon nor its native modules. The host of the game only: it writes files on the server's machine.
local native=mmdhl.native
local L=mmdhl.L
local sharedTextures={'normal','lightwarptexture','phong_exp'}
-- The package's variant names and the carrier role each is fitted as.
local variants={ragdoll='ragdoll',player='player',arms='arms',friendly='citizen',enemy='combine'}
local function say(p,text) if IsValid(p) then p:PrintMessage(HUD_PRINTCONSOLE,text..'\n') else MsgN(text) end end
local function allowed(p) return not IsValid(p) or game.SinglePlayer() or p:IsListenServerHost() end
local function isAsset(id) return isstring(id) and #id==64 and not id:find('[^a-f0-9]') end
local function lookedAt(p)
 if not IsValid(p) then return nil end
 local ent=p:GetEyeTrace().Entity
 if IsValid(ent) and mmdhl.IsMMD(ent) then return mmdhl.GetAsset(ent) end
end
function mmdhl.ExportSourceModel(p,id,name,gender,done)
 if not isAsset(id) then done(nil,L'source_export.error.no_model') return end
 if gender~='female' and gender~='male' then done(nil,L'source_export.error.gender') return end
 mmdhl.LoadAsset(id,function(info,err)
  if not info then done(nil,err) return end
  local requested={}
  for variant,role in pairs(variants) do
   -- The same fit a spawn would get: the player's settings, saved bone pins and animation profile.
   local options=mmdhl.WithSpawnDefaults(p,{role=role,gender=gender})
   options.role=role options.gender=gender
   local prepared,e=mmdhl.ActorOptions(options) if not prepared then done(nil,e) return end
   prepared.boneMap=mmdhl.SavedBoneMap(id)
   requested[variant]=prepared
  end
  local textures={}
  for _,file_name in ipairs(sharedTextures) do
   local path='materials/mmdhl/scmi/'..file_name..'.vtf'
   textures[path]=file.Read(path,'GAME')
  end
  local raw,e=native.ExportSourceModel(id,util.TableToJSON(requested),name,textures)
  if not raw then done(nil,e) return end
  done(util.JSONToTable(raw))
 end)
end
concommand.Add('mmdhl_export_source_model',function(p,_,args)
 if not allowed(p) then say(p,L'source_export.error.host_only') return end
 -- [asset id] [name] [female|male]; without an id, the model the player looks at.
 local rest={unpack(args)}
 local id
 if isAsset(rest[1]) then id=table.remove(rest,1) else id=lookedAt(p) end
 if not id then say(p,L'source_export.usage') return end
 mmdhl.ExportSourceModel(p,id,rest[1] or '',rest[2] or 'female',function(result,err)
  if not result then say(p,L('source_export.error.failed',{reason=tostring(err)})) return end
  say(p,L('source_export.done',{folder=result.folder}))
  say(p,L'source_export.install')
  for _,warning in ipairs(result.warnings or {}) do say(p,L('source_export.warning',{text=warning})) end
  say(p,L'source_export.terms')
 end)
end,nil,'Export an imported character as a standalone addon with a ragdoll, playermodel and NPCs: mmdhl_export_source_model [asset id, default the model you look at] [name] [female|male]')
