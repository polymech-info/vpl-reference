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

--This example uses the scene from 06_SplitMesh and use ReadChannels from file to automate the channels' blending
 
--Exporting as Level with SplitMesh Active without reading channels from file
--ForceAllUVs must be active
sFilename= "12_Read_Channels_from_file_OFF.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=true
bForceAllUVs=true
bReadChannels=false
sReadChannelsFilename=""
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup bReadChannels sReadChannelsFilename
--You should get 2 Meshes with 2 additionnals Channels and 2 3DObjects.
--To see the result in Dev, change manually the channel blending of Red2 and Purple2 to src=ONE, dest=ONE of Plane01_Mesh and Plane01_Mesh_SM1
--Compare with a rendering done in Max and tweak the channel blending in Dev. 
-----------------------------------

--Exporting as Level with SplitMesh Active and Reading Channels from file
--ForceAllUVs must be active
sFilename= "12_Read_Channels_from_file_ON.cmo"
iExportAs= 4 --export as level
sStartingCameraName="Camera01"
bSplitMesh=true
bForceAllUVs=true
bReadChannels=true
sReadChannelsFilename="MyChannels.txt"
--Create a file with the settings, you can create it with a text editor to, but it's good to have everything in one file	
MyFile= createFile sReadChannelsFilename
MyFile= openFile sReadChannelsFilename mode:"w"
format "SetChannel \"Plane01_Mesh\" \"Red1\" true true srcalpha invsrcalpha\n" to: MyFile
format "SetChannel \"Plane01_Mesh\" \"Red2\" true true one one\n" to: MyFile
format "SetChannel \"Plane01_Mesh_SM1\" \"Purple1\" true true srcalpha invsrcalpha\n" to: MyFile
format "SetChannel \"Plane01_Mesh_SM1\" \"Purple2\" true true one one\n" to: MyFile
close MyFile
--DoExport
export2Nmo sFilename bOnlySelected iExportAs bConvertToSkin bStoreOnlyTextureFileName bUnitIsMeter iReportLevel iSamplingStepForDeformables iSamplingStepForKeyFrames sCharacterName sAnimationName bGroupToPlace bSaveBipedGeom iCompressionLevel bAlignAnimOnZ bReduceRedondantKeys bShellMaterialExportBoth bIgnore1KeyAnimation bExportAnimation fReduceKeysThreshold bForceAllUVs bSplitMesh bLOD bSplinesAsDummies bExportAlphaMap bUsePower2 bForce1x1Ratio iResizeMethod bDeactivateMeshChannels bHideHelpers bDASIAnimation bDASIMesh bDASIMaterial bDASITexture sStartingCameraName bSelectionAsGroup  bReadChannels sReadChannelsFilename
--The Meshes Channels are updated correctly. You won't have to tweak them manually at each export.
-----------------------------------
