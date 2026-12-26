#pragma once
#include "HanamiBlossomLedger.h"
namespace WildwoodStudio::HanamiAttachedSprayGate{
// Future actual source export: per admitted native skeletal mesh and material,
// source face and occupied alpha texel, barycentric position, actual source
// attachment/rig weights and two independently sampled deformed poses.
// A fixed detached study MUST NOT satisfy this authoritative gate.
struct Proof{
 std::uint64_t MeshIdentity=0,MaterialIdentity=0,SourceFaceIdentity=0,SprayIdentity=0;
 bool LicensedExact=false,ActualApprovedLoosePetal=false,ActualNativeFace=false,ActualOccupiedFlowerAlpha=false,ActualSprayAttachment=false,ActualBoneWeights=false;
 bool ActualDeformedPoint=false,ActualInheritedVelocity=false,ActualSourceCount=false;
 unsigned PhysicalPetals=0;
 bool Ready()const{return MeshIdentity&&MaterialIdentity&&SourceFaceIdentity&&SprayIdentity&&LicensedExact&&ActualApprovedLoosePetal&&ActualNativeFace&&ActualOccupiedFlowerAlpha&&ActualSprayAttachment&&ActualBoneWeights&&ActualDeformedPoint&&ActualInheritedVelocity&&ActualSourceCount&&PhysicalPetals;}
};
inline Unwritten::Hanami::PhysicalSource Admit(const Proof& P){if(!P.Ready())return {};return {P.MaterialIdentity,P.MeshIdentity,P.PhysicalPetals,true,true,true,true,true};}
}
