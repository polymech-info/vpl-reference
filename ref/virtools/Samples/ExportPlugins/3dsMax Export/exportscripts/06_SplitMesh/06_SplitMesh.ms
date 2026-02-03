--Virtools Export Variables with Default Values
sFilename= ""
bOnlySelected= false
iExportAs= 3
bConvertToSkin=false
bStoreOnlyTextureFileName=false
bUnitIsMeter=false
iReportLevel= 0
iSamplingStepForDeformables=1
iSamplingStepForKeyFrames=1
sCharacterName="sCharacterName"
sAnimationName="sAnimationName"
bGroupToPlace=false
bSaveBipedGeom=false
iCompressionLevel=0
bAlignAnimOnZ=false
bReduceRedondantKeys=false
bShellMaterialExportBoth=false
bIgnore1KeyAnimation=false
bExportAnimation=false
fReduceKeysThreshold=0.0
bForceAllUVs=false
bSplitMesh=false
bLOD=false
bSplinesAsDummies=false
bExportAlphaMap=false
bUsePower2=false
bForce1x1Ratio=false
iResizeMethod=0
bDeactivateMeshChannels=false
bHideHelpers=false
bDASIAnimation=false
bDASIMesh=false
bDASIMaterial=false
bDASITexture=false
sStartingCameraName="sStartingCameraName"
bSelectionAsGroup=false

--This example shows an export of a multisub material containing 2 composite materials.
--The blending properties of composite materials (Add, Sub and Mul with the amount) are not exported. 
--You must set them manualy in Dev or use the exporter ReadChannels from File feature. 
 
--Exporting as Level with SplitMesh Active
--ForceAllUVs must be active
sFilename= "06_SplitMesh_ForceUVsON_SplitMeshON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=true
bForceAllUVs=true
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--You should get 2 Meshes with 2 additionnals Channels and 2 3DObjects.
--To see the result in Dev, change manually the channel blending of Red2 and Purple2 to src=ONE, dest=ONE of Plane01_Mesh and Plane01_Mesh_SM1
--Compare with a rendering done in Max and tweak the channel blending in Dev. 
-----------------------------------

--Exporting as Level with SplitMesh Inactive and ForceUV=ON
sFilename= "06_SplitMesh_ForceUVsON_SplitMeshOFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=false
bForceAllUVs=true
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--The UVs channels are exported but the channels materials were not applied.
-----------------------------------

--Exporting as Level with SplitMesh Active and ForceUV=Off
sFilename= "06_SplitMesh_ForceUVsOFF_SplitMeshON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=true
bForceAllUVs=false
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--When you do not ForceUVs you get corrupted UVs channels. Look at the Colored lights layer and compare it to what you have in Max.
-----------------------------------

--Exporting as Level with SplitMesh Inactive and ForceUV=Off
sFilename= "06_SplitMesh_ForceUVsOFF_SplitMeshOFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=false
bForceAllUVs=false
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--By default you cannot use a multisub material with composite. You only get the base material of the 2 multisubs materials in the same mesh.
-----------------------------------