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
 
--Exporting as Level with bExportAlphaMap=ON
sFilename= "10_Export_Alpha_Map_ON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bExportAlphaMap=true
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
--When an opacity map is detected a new texture is created and it's alpha channel is replace with the opacity map.
--Mapping channels must be the same for the diffuse and opacity map.
--Tip:
--You can also use a composite material with the base channel containing the opacity map.
--Plane02 use this technique but you must set the channels blending manually in Virtools Dev.
--	Plane02.Mesh.Channel[WoodBase].srcblend=SrcColor
--	Plane02.Mesh.Channel[WoodBase].destblend=DestColor
--	Plane02.Material[Opacity].mode=custom
--	Plane02.Material[Opacity].blend=on
--	Plane02.Material[Opacity].srcblend=DestColor
--	Plane02.Material[Opacity].destblend=SrcColor
-- The result can give you a good work around.
-----------------------------------

--Exporting as Level with bExportAlphaMap=OFF
sFilename= "10_Export_Alpha_Map_OFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bExportAlphaMap=false
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-----------------------------------