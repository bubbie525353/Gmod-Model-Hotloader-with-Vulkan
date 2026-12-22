#include "rig.hpp"
#include <algorithm>
namespace mmd {
// A standalone Source model: the carrier's skeleton, hitboxes and PHY with the model's real mesh in
// the MDL/VVD/VTX, plus its VMT/VTF files, in one GMA that loads without this addon or its native
// modules (the offline SCMI workflow's result, made from the hot loader's import and fit).
Json exportSourceModel(const fs::path& cache,const Rig& rig,const Model& model,Bytes physics,const std::string& proposed,const std::map<std::string,Bytes>& extraFiles){
 if(rig.bodies.size()!=18)throw std::runtime_error("Only a ragdoll-bodied (18 body) model can be exported");
 if(rig.manifest.value("role",std::string("ragdoll"))=="arms")throw std::runtime_error("A first-person arms model cannot be exported");
 // Engine paths stay ASCII. The folder is fixed so an export never replaces a stock model, and the
 // MDL header holds 63 characters ("mmd_export/" + name + "/" + name + ".mdl").
 auto slug=readableName(proposed.empty()?rig.manifest.value("name",std::string("model")):proposed,20);
 std::string clean;for(char c:slug)clean+=(std::isalnum((unsigned char)c)||c=='_'||c=='-')?char(std::tolower((unsigned char)c)):'_';
 if(clean.empty())clean="model";
 Rig out=rig;out.path="models/mmd_export/"+clean+"/"+clean+".mdl";
 auto files=carrierFiles(out,nullptr,&model);
 auto stem=out.path.substr(0,out.path.size()-4);
 if(physics.empty())throw std::runtime_error("The collision model (PHY) is missing");
 files[stem+".phy"]=std::move(physics);
 std::map<std::string,GmaEntry> package;
 for(auto& [path,bytes]:files)package[path].data=std::move(bytes);
 auto id=rig.manifest.at("asset").get<std::string>();
 for(auto& [path,entry]:sourceMaterialFiles(cache,id,readJson(cache/L"assets"/wide(id)/L"manifest.json")))package[path]=std::move(entry);
 Json warnings=Json::array();
 // The SCMI materials reference three shared textures; the caller supplies them so the package stands alone.
 for(auto path:{"materials/mmdhl/scmi/normal.vtf","materials/mmdhl/scmi/lightwarptexture.vtf","materials/mmdhl/scmi/phong_exp.vtf"}){
  auto it=extraFiles.find(path);if(it!=extraFiles.end()&&!it->second.empty())package[path].data=it->second;
  else warnings.push_back(std::string("The shared texture ")+path+" was not available: the model's materials need it from the Model Hotloader addon, or will show as missing textures without it");
 }
 for(auto& [path,bytes]:extraFiles)if(!package.contains(path)&&path.starts_with("materials/"))package[path].data=bytes;
 if(!rig.morphs.empty())warnings.push_back("Facial morphs (flexes) are not exported: the model has no flex animation");
 warnings.push_back("Hair, skirt and other secondary (jiggle) bones are merged into the nearest of the 56 ValveBiped bones and do not move on their own");
 auto dir=cache/L"exports"/L"source";fs::create_directories(dir);
 auto file=clean+"-"+rig.key.substr(0,8)+".gma";auto gma=dir/wide(file);
 writeGma(gma,package,"Model Hotloader Source model "+clean);
 std::error_code ec;auto size=fs::file_size(ioPath(gma),ec);
 return {{"gma","data/mmd_hotloader/exports/source/"+file},{"model",out.path},{"files",package.size()},{"bytes",ec?0:size},{"warnings",warnings}};
}
}
