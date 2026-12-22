#pragma once
#include "rig.hpp"
#include "rig_writer.hpp"
namespace mmd {
std::vector<uint8_t> firstPersonTriangles(const Model&,const Rig&,bool arms);
void writeArmsGeometry(StudioWriter& mdl,StudioWriter& vvd,StudioWriter& vtx,const Rig&,const Model&);
// The model's whole mesh, skinned to the carrier bones, for a standalone Source model: bodypart 0
// ("body", always shown) holds the materials from the 32nd on, then each of the first 31 materials is
// its own bodygroup with a "visible" and a "hidden" (empty) model, as the carrier's toggles.
struct BodyMesh{unsigned material=0;std::vector<unsigned> vertices;std::vector<uint16_t> indices;};
struct BodyModel{std::vector<BodyMesh> meshes;size_t first=0,count=0;};
struct BodyPart{std::string name;int base=1;std::vector<BodyModel> models;};
struct BodyGeometry{std::vector<BodyPart> parts;size_t total=0;btVector3 lo{0,0,0},hi{0,0,0};};
// Throws a readable error when the mesh cannot be a Source model (no triangles, or more than 65535
// vertices in one bodygroup).
BodyGeometry planBodyGeometry(const Rig&,const Model&);
// Replaces the empty bodyparts of a carrier's MDL, VVD and VTX with the planned meshes.
void writeBodyGeometry(StudioWriter& mdl,StudioWriter& vvd,StudioWriter& vtx,const Rig&,const Model&,const BodyGeometry&);
}
