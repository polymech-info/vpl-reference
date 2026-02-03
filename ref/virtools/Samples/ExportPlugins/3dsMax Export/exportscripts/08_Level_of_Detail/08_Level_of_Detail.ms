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
 
--Exporting as Level with bLOD=ON
sFilename= "08_Level_of_Detail_ON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bLOD=true
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--An LOD Option attribute was attached to the Teapot 3DObject.
--To test the LOD you can add a LOD Manager Options BB in a Level Script and run the composition.
--When you dolly in and out, you should see the Teapot Color change.
--Blue is near, Red medium and Green far 
-----------------------------------

--Exporting as Level with bLOD=OFF
sFilename= "08_Level_of_Detail_OFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bLOD=false
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--Here you see that 3DObjects were not removed.
-----------------------------------

