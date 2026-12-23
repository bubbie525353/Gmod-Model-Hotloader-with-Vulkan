#include "rig.hpp"
#include <algorithm>
namespace mmd {
namespace {
// The hot loader's VMTs are written for its own renderer. A stock studio model has no vertex colours,
// and Source cannot blend single triangles, so a clearly see-through part blends as a whole.
std::string standaloneVmt(std::string text,const Material& m){
 auto drop=[&](const std::string& key){auto at=text.find("\""+key+"\"");if(at!=text.npos){auto end=text.find('\n',at);text.erase(at,end==text.npos?text.npos:end-at+1);}};
 drop("$vertexcolor");
 bool faded=m.alpha>0&&m.alpha<.99f,soft=m.translucentTexture&&m.softCoverage>=.5f;
 if(faded||soft){
  for(auto key:{"$translucent","$alphatest","$alphatestreference","$allowalphatocoverage"})drop(key);
  auto end=text.rfind('}');std::string add="\"$translucent\" \"1\"\n";
  if(faded)add+="\"$alpha\" \""+std::to_string(m.alpha)+"\"\n";
  text.insert(end,add);
 }
 return text;
}
std::string registration(const std::string& slug,const std::string& title){
 const std::string base="models/mmd_export/"+slug+"/"+slug,key="mmd_export_"+slug;
 // A JSON string is a valid Lua string once control characters are gone.
 std::string clean;for(char c:title)if((unsigned char)c>=32)clean+=c;
 auto quoted=Json(clean).dump(-1,' ',false,Json::error_handler_t::replace);
 std::string out="-- Registers the playermodel, its hands and the NPCs of one exported character.\nif SERVER then AddCSLuaFile() end\n";
 out+="local name="+quoted+"\n";
 out+="player_manager.AddValidModel(name,\""+base+"_player.mdl\")\n";
 out+="player_manager.AddValidHands(name,\""+base+"_arms.mdl\",0,\"0000000\")\n";
 out+="list.Set(\"PlayerOptionsModel\",name,\""+base+"_player.mdl\")\n";
 out+="list.Set(\"NPC\",\""+key+"_friendly\",{Name=name..\" (friendly)\",Class=\"npc_citizen\",Category=\"Exported characters\",Model=\""+base+"_friendly.mdl\",KeyValues={citizentype=4},Weapons={\"weapon_pistol\",\"weapon_smg1\"}})\n";
 out+="list.Set(\"NPC\",\""+key+"_enemy\",{Name=name..\" (enemy)\",Class=\"npc_combine_s\",Category=\"Exported characters\",Model=\""+base+"_enemy.mdl\",Weapons={\"weapon_smg1\",\"weapon_ar2\"}})\n";
 return out;
}
}
// A standalone Source addon folder, garrysmod/addons/mmd_export_<name>: a ragdoll, a playermodel with
// c_arms, a friendly and an enemy NPC, their materials and the Lua that registers them. It needs
// neither this addon nor its native modules.
Json exportSourceAddon(const fs::path& cache,const Model& model,const std::vector<SourceVariant>& variants,const std::string& proposed,const std::map<std::string,Bytes>& extraFiles){
 auto id=model.id;
 // Engine paths stay ASCII and the MDL header holds 63 characters, so the folder name is short; the
 // asset id keeps two characters with the same name apart.
 auto title=proposed.empty()?model.name:proposed;
 std::string slug;for(char c:readableName(title,8))slug+=std::isalnum((unsigned char)c)?char(std::tolower((unsigned char)c)):'_';
 if(slug.empty())slug="model";
 slug+="_"+id.substr(0,6);
 if(model.materials.size()>128)throw std::runtime_error("The model has more than 128 materials, which Source does not allow. Merge materials and export again");
 std::map<std::string,GmaEntry> files;
 auto shared=sourceMaterialFiles(cache,id,readJson(cache/L"assets"/wide(id)/L"manifest.json"));
 // Its own material folder, so the running addon's materials of the same model never stand in for these.
 for(size_t i=0;i<model.materials.size();i++){
  auto it=shared.find("materials/"+materialPath(id,i,model.materials[i].name)+".vmt");
  if(it==shared.end())throw std::runtime_error("A material file is missing; import the model again");
  auto vmt=standaloneVmt(std::string(it->second.data.begin(),it->second.data.end()),model.materials[i]);
  files["materials/mmd_export/"+slug+"/m"+std::to_string(i)+".vmt"].data=Bytes(vmt.begin(),vmt.end());
  shared.erase(it);
 }
 for(auto& [path,entry]:shared)if(!path.ends_with(".vmt"))files[path]=std::move(entry);
 for(auto& variant:variants){
  bool arms=variant.name=="arms";
  if(!arms&&variant.rig.bodies.size()!=18)throw std::runtime_error("Only a ragdoll-bodied (18 body) model can be exported");
  Rig out=variant.rig;
  out.path="models/mmd_export/"+slug+"/"+slug+(variant.name=="ragdoll"?std::string():"_"+variant.name)+".mdl";
  for(size_t i=0;i<out.manifest["materials"].size();i++)out.manifest["materials"][i]["path"]="mmd_export/"+slug+"/m"+std::to_string(i);
  for(auto& [path,bytes]:carrierFiles(out,arms?&model:nullptr,arms?nullptr:&model))files[path].data=bytes;
  if(!arms){
   if(variant.physics.empty())throw std::runtime_error("The collision model (PHY) is missing");
   files[out.path.substr(0,out.path.size()-4)+".phy"].data=variant.physics;
  }
 }
 Json warnings=Json::array();
 // The materials use three shared textures; the caller supplies them so the addon stands alone.
 for(auto path:{"materials/mmdhl/scmi/normal.vtf","materials/mmdhl/scmi/lightwarptexture.vtf","materials/mmdhl/scmi/phong_exp.vtf"}){
  auto it=extraFiles.find(path);
  if(it==extraFiles.end()||it->second.empty())throw std::runtime_error(std::string("The shared texture ")+path+" could not be read; check that the Model Hotloader addon files are installed");
  files[path].data=it->second;
 }
 auto lua=registration(slug,title);
 files["lua/autorun/mmd_export_"+slug+".lua"].data=Bytes(lua.begin(),lua.end());
 auto json=Json{{"title",title},{"type","model"},{"tags",{"roleplay"}},{"ignore",Json::array()}}.dump(1,' ',false,Json::error_handler_t::replace);
 files["addon.json"].data=Bytes(json.begin(),json.end());
 warnings.push_back("Facial expressions are not exported");
 warnings.push_back("Hair, skirts and other secondary bones do not jiggle");
 // <garrysmod>/data/mmd_hotloader is the cache. An earlier export of this character is replaced;
 // a folder this export did not make is left alone.
 auto dir=cache.parent_path().parent_path()/L"addons"/wide("mmd_export_"+slug);
 if(fs::exists(dir)){
  if(!fs::is_regular_file(dir/L"lua"/L"autorun"/wide("mmd_export_"+slug+".lua")))throw std::runtime_error("garrysmod/addons/mmd_export_"+slug+" already exists and was not made by this export; rename or remove it");
  fs::remove_all(dir);
 }
 // The registration script marks the folder as ours, so write it first.
 auto save=[&](const std::string& name,const GmaEntry& entry){auto target=(dir/wide(name)).make_preferred();fs::create_directories(target.parent_path());
  if(entry.file.empty())writeAtomic(target,entry.data);else fs::copy_file(ioPath(entry.file),ioPath(target),fs::copy_options::overwrite_existing);};
 auto marker="lua/autorun/mmd_export_"+slug+".lua";
 save(marker,files.at(marker));
 for(auto& [name,entry]:files)if(name!=marker)save(name,entry);
 return {{"folder","garrysmod/addons/mmd_export_"+slug},{"files",files.size()},{"warnings",warnings}};
}
}
