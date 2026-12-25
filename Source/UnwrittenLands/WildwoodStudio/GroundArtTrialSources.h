#pragma once
#include "CoreMinimal.h"
namespace WildwoodStudio::ForestArt::GroundArtTrial {
// Real native fresh graph + explicit isolated private trial. Not release authority.
inline constexpr TCHAR SourceManifest[]=TEXT("d745f347f400ec740e8715f01b43c92dc65df5c20a08bba094f1539eb3e8a620");
inline constexpr unsigned ApprovedCount=13;
inline constexpr TCHAR ReceiptSHA1[]=TEXT("a01c3964c545600234738297ca63c5ee20890c5c");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("fb22299444b4c546f88b189416f4a9e5c04ccf5a0452ffb7d51b80932602fce4");
struct Source {const TCHAR* Package;const TCHAR* Material;double WidthM,DepthM,HeightM,RootZCm;unsigned Triangles,Slots;};
inline constexpr Source Sources[13]={
    {TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_a"),TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Materials/M_dry_branches_medium_01.M_dry_branches_medium_01"),0.3230637360,1.2991529083,0.3409852898,-1.6527701616,5933,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_b"),TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Materials/M_dry_branches_medium_01.M_dry_branches_medium_01"),0.1511637926,1.0385037994,0.1418873593,-0.1791591346,5254,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_c"),TEXT("/Game/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Materials/M_dry_branches_medium_01.M_dry_branches_medium_01"),0.1305689621,0.7771258545,0.1432597935,-0.4619857073,5616,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_a"),TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.M_grass_medium_02"),0.1191218567,0.1197624159,0.1569303781,-0.2838333249,714,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_b"),TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.M_grass_medium_02"),0.1791269970,0.1992683697,0.1795640111,-0.4036381245,1760,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_c"),TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.M_grass_medium_02"),0.2616771317,0.2495103455,0.2316615033,-0.5509788990,1215,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_d"),TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.M_grass_medium_02"),0.3173760986,0.3619257355,0.2603764862,-0.5133261085,2489,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_e"),TEXT("/Game/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.M_grass_medium_02"),0.3555693817,0.4332465553,0.4032361338,-0.3431675136,1664,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_a_LOD0"),TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.M_celandine_01"),0.2757267761,0.2282357788,0.1858516234,-0.7033416629,622,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_b_LOD0"),TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.M_celandine_01"),0.2517130280,0.3066580105,0.1445283276,-0.5121093392,599,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_c_LOD0"),TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.M_celandine_01"),0.2571471596,0.1863399696,0.1755873591,-0.3606730103,4301,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_d_LOD0"),TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.M_celandine_01"),0.1867366028,0.2229274464,0.1494978908,-0.3715887368,3002,1},
    {TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_e_LOD0"),TEXT("/Game/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.M_celandine_01"),0.1882798767,0.2163059139,0.1236581728,-0.4132587612,442,1},
};
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
inline constexpr unsigned SealCount=26;
inline constexpr Seal Seals[]={
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/Materials/M_celandine_01.uasset"),TEXT("bdd16aa9da43cfb9aa00d644f7aebc044f7c3e21")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_a_LOD0.uasset"),TEXT("2f469218fc565c3a6363d1b3d9ae182bf246e884")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_b_LOD0.uasset"),TEXT("36c2ce2955683dc9e7d24532a333d8bb45a9652e")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_c_LOD0.uasset"),TEXT("56c170a48f2663a185423435ad46f5acab0374c1")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_d_LOD0.uasset"),TEXT("683447b3a37a600245438bb27555c6836ea726d9")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/StaticMeshes/celandine_01_2k_celandine_01_e_LOD0.uasset"),TEXT("c19cc312097343e99e08e6ed7c1ade77f98717b4")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/Textures/T_ARM.uasset"),TEXT("563eb3cf76f349a7092ab6e0abfafe9bac987670")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/Textures/T_Diffuse.uasset"),TEXT("14445552cd195672fb01e229335f449b7b62116d")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/celandine_01/Textures/T_Normal.uasset"),TEXT("66f6267e908068b06b7c17127f8d21fce6039b6a")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Materials/M_dry_branches_medium_01.uasset"),TEXT("accc958edf0bda20ae132f1aad027f26fbaa56eb")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_a.uasset"),TEXT("42a8700d3e0f5b5ae3f3fbd1078d8ad3af190cfd")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_b.uasset"),TEXT("61c7761d319d6b37e7c261a3719ef371092fc294")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_2k_dry_branches_medium_01_c.uasset"),TEXT("aa4f44412b3ef097b45315dd50cb57a590cffcdc")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Textures/T_ARM.uasset"),TEXT("8996ac25505561e3342ed27a56842670d86d5d8b")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Textures/T_Diffuse.uasset"),TEXT("0f50d64e2655c6da0559c79d0781ff45158fbf14")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/dry_branches_medium_01/Textures/T_Normal.uasset"),TEXT("5bf7a8d10bfb3eab98b77927887d3450c90c204b")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/Materials/M_grass_medium_02.uasset"),TEXT("3ac0a63c23a79a15115cc1d6a71458a78bdc33a5")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_a.uasset"),TEXT("ada4323df2a300770496d1cf348d5ab21ae65904")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_b.uasset"),TEXT("76130c71a2e25aa971f1ce240ff1b63f6352ec75")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_c.uasset"),TEXT("5a22f2582dbba9ac3ad731398fc23b316f5a769c")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_d.uasset"),TEXT("c403a0d0173d5151a38d0bd2acc6d7b9006268fc")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/StaticMeshes/grass_medium_02_2k_grass_medium_02_e.uasset"),TEXT("9efa7370361aab31839136722283fc3ee430bbc0")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/Textures/T_ARM.uasset"),TEXT("3b77ac1f2ecb556efb3c14e55e4744669c7e7359")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/Textures/T_Diffuse.uasset"),TEXT("124371ba0a9f1ed97c14293e2a8964db2cf1d250")},
    {TEXT("Content/Foundry/StudioGroundArtCC0/grass_medium_02/Textures/T_Normal.uasset"),TEXT("4b1169c17346b6686a9baf092c9b80584029fb39")},
    {TEXT("Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"),TEXT("1bec4e199e9766ec0c7f7a45a3e1596c64270850")},
};
}
