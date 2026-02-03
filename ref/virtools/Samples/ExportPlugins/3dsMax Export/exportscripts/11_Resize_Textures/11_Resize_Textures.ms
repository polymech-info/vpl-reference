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

 
--Exporting as Level without any Resizing
sFilename= "11.1_Resize_Textures_NoResize.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
--CheckBox Resize is unchecked  
bUsePower2=false
bForce1x1Ratio=false
iResizeMethod=0
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is not a power of 2 (550x454)
-----------------------------------

--Exporting as Level with Resize Nearest Power of 2
sFilename= "11.2_Resize_Textures_NearestPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=false --Square is off
iResizeMethod=0 --0 means Nearest Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (512x512)
-----------------------------------

--Exporting as Level with Resize Lower Power of 2
sFilename= "11.3_Resize_Textures_LowPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=false --Square is off
iResizeMethod=1 --1 means Lower Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (512x256)
-----------------------------------

--Exporting as Level with Resize Higher Power of 2
sFilename= "11.4_Resize_Textures_HighPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=false --Square is off
iResizeMethod=2 --2 means Higher Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (1024x512)
-----------------------------------

--Exporting as Level with Square Resize Nearest Power of 2
sFilename= "11.5_Resize_Textures_SquareNearestPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=true --Square is on
iResizeMethod=0 --0 means Nearest Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (512x512)
-----------------------------------

--Exporting as Level with Square Resize Lower Power of 2
sFilename= "11.6_Resize_Textures_SquareLowPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=true --Square is on
iResizeMethod=1 --1 means Lower Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (512x512)
-----------------------------------

--Exporting as Level with Square Resize Higher Power of 2
sFilename= "11.7_Resize_Textures_SquareHighPOW2.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"

bUsePower2=true --CheckBox Resize Texture is on
bForce1x1Ratio=true --Square is on
iResizeMethod=2 --2 means Higher Power of 2

export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup
-- You'll get a texture that is a power of 2 (1024x1024)
-----------------------------------

