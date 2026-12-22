-- Server only. mmdhl_export_source_model: writes a standalone Source model (a GMA with the MDL,
-- VVD, VTX, PHY, VMT and VTF files) of an imported character, which loads in Garry's Mod without
-- this addon. The host of the game only: it writes files on the machine that runs the server.
local native=mmdhl.native
local L=mmdhl.L
local sharedTextures={'normal','lightwarptexture','phong_exp'}
local roles={ragdoll=true,player=true,citizen=true,combine=true}
local function say(p,text) if IsValid(p) then p:PrintMessage(HUD_PRINTCONSOLE,text..'\n') else MsgN(text) end end
local function allowed(p) return not IsValid(p) or game.SinglePlayer() or p:IsListenServerHost() end
-- Asset ids are 64 lowercase hex characters; with none given, the model the player looks at.
local function assetOf(p,arg)
 if arg and arg~='' then return arg end
 if not IsValid(p) then return nil end
 local ent=p:GetEyeTrace().Entity
 if IsValid(ent) and mmdhl.IsMMD(ent) then return mmdhl.GetAsset(ent) end
end
function mmdhl.ExportSourceModel(p,id,name,role,done)
 if not isstring(id) or #id~=64 or id:find('[^a-f0-9]') then done(nil,L'source_export.error.no_model') return end
 if not roles[role] then done(nil,L'source_export.error.role') return end
 mmdhl.LoadAsset(id,function(info,err)
  if not info then done(nil,err) return end
  local options={role=role,boneMap=mmdhl.SavedBoneMap(id)}
  local textures={}
  for _,file_name in ipairs(sharedTextures) do
   local path='materials/mmdhl/scmi/'..file_name..'.vtf'
   textures[path]=file.Read(path,'GAME')
  end
  local raw,e=native.ExportSourceModel(id,util.TableToJSON(options),name,textures)
  if not raw then done(nil,e) return end
  done(util.JSONToTable(raw))
 end)
end
concommand.Add('mmdhl_export_source_model',function(p,_,args)
 if not allowed(p) then say(p,L'source_export.error.host_only') return end
 local id=assetOf(p,args[1])
 if not id then say(p,L'source_export.usage') return end
 local role=args[3] or 'ragdoll'
 mmdhl.ExportSourceModel(p,id,args[2] or '',role,function(result,err)
  if not result then say(p,L('source_export.error.failed',{reason=tostring(err)})) return end
  say(p,L('source_export.done',{model=result.model,file='garrysmod/'..result.gma}))
  say(p,L'source_export.install')
  for _,warning in ipairs(result.warnings or {}) do say(p,L('source_export.warning',{text=warning})) end
  say(p,L'source_export.terms')
 end)
end,nil,'Export an imported character as a standalone Source model (a .gma that needs no addon): mmdhl_export_source_model [asset id, default the model you look at] [name] [ragdoll|player|citizen|combine]')
