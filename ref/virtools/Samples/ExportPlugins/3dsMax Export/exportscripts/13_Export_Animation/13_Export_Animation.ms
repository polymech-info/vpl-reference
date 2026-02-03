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
bReadChannels=false
sReadChannelsFilename=""

--This example shows the export of a bone structure with an attached skin. 
--The Export Animation option controls if animation are exported.
 
--Exporting as Level without animation
sFilename= "13_Export_Animation_OFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bExportAnimation=false
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup bReadChannels sReadChannelsFilename
--No animation is created.
-----------------------------------

--Exporting as Level with animation
sFilename= "13_Export_Animation_ON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
sAnimationName="TakeBlock"
bExportAnimation=true
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup bReadChannels sReadChannelsFilename
--an Animation is created. Add a PlayGlobalAnimation BB to test it.
-----------------------------------
