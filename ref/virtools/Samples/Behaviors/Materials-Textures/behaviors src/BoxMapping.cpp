/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Box Mapping
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////


#include "precomp.h"


CKObjectDeclaration	*FillBehaviorBoxMappingDecl();
CKERROR CreateBoxMappingProto(CKBehaviorPrototype **);
int BoxMapping(const CKBehaviorContext& behcontext);


// input parameters
enum 
{
	InParam_Channel = 0,
	InParam_MappingReferential,	
	InParam_GlobalTiling,
	InParam_UVTile,
	InParam_UVOffset,
	InParam_AdjustReferentialToBoundingBox,
	InParam_RebuildTangentSpaceVectors
};


int GetSinglePassMaxTextureNumber( CKContext *ctx );

CKObjectDeclaration	*FillBehaviorBoxMappingDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Box Mapping");	
	od->SetDescription("Applies a box mapping to an object. Project on the box face that match each triangle normal most closely.");	
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0xf8e19ec, 0x8a038cb));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateBoxMappingProto);
	od->SetCompatibleClassId(CKCID_3DOBJECT);
	od->SetCategory("Materials-Textures/Mapping");
	return od;
}


CKERROR CreateBoxMappingProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Box Mapping");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareOutput("Out");
	
	proto->DeclareInParameter("Channel", CKPGUID_INT, "-1");
	proto->DeclareInParameter("Mapping Referential", CKPGUID_3DENTITY);
	proto->DeclareInParameter("Global Tile", CKPGUID_FLOAT,"1");	
	proto->DeclareInParameter("UV Tile", CKPGUID_2DVECTOR,"1,1");
	proto->DeclareInParameter("UV Offset", CKPGUID_2DVECTOR,"0,0");
	proto->DeclareInParameter("Adjust Referential To Bounding Box", CKPGUID_BOOL, "FALSE");
	proto->DeclareInParameter("Rebuild Tangent Space Vectors", CKPGUID_BOOL, "FALSE");
	
	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(BoxMapping);
	proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);

	*pproto = proto;
	return CK_OK;
	
}

int BoxMapping(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	// Set IO states
	beh->ActivateInput(0, FALSE);
	beh->ActivateOutput(0, TRUE);
	
	CK3dEntity *ent = (CK3dEntity *) beh->GetTarget();
	if( !ent ) return CKBR_OWNERERROR;
	
	CK3dEntity *referential = (CK3dEntity *) beh->GetInputParameterObject(InParam_MappingReferential);

	CKMesh *mesh = ent->GetCurrentMesh();
	if(!mesh) return CKBR_OK;


	// TMP TMP (debug code) : add a channel to test that it isn't corrupt	
	/*CKMaterial* mat = CKMaterial::Cast(behcontext.Context->GetObjectByName("Blood material"));
	if (mesh->GetChannelByMaterial(mat) == -1)
	{
		int chanIndex = mesh->AddChannel(mat);	
		mesh->SetChannelFaceIndices(chanIndex, 32 * 3, mesh->GetFacesIndices());
	}*/	
	
	/*
	char buf[512];
	sprintf(buf, "Entry mesh has %u vertices before box mapping \n", mesh->GetVertexCount());
	OutputDebugString(buf);		
	*/
	
	

	// Must dissociate all faces prior to the mapping (it is not continuous)
	// Vertices	
		
	CKBOOL adjustReferentialToBoundingBox = FALSE;
	CKBOOL rebuildTangentSpace = FALSE;
	
	beh->GetInputParameterValue(InParam_AdjustReferentialToBoundingBox, &adjustReferentialToBoundingBox);

	// UVS
	int channel = -1;
	beh->GetInputParameterValue(InParam_Channel, &channel);

	if (channel == -1 && (mesh->GetFlags() & VXMESH_GENTANSPACE))
	{
		beh->GetInputParameterValue(InParam_RebuildTangentSpaceVectors, &rebuildTangentSpace);
		if (rebuildTangentSpace)
		{
			// get rid of tangent vectors, no need to keep them for the dissociate / merge operation
			mesh->SetFlags(mesh->GetFlags() & ~VXMESH_GENTANSPACE); 
		}
	}	



	mesh->DissociateAllFaces();	
	
	CKDWORD vStride;
	const BYTE* vertices = (const BYTE*) mesh->GetPositionsPtr(&vStride);
	int verticescount = mesh->GetVertexCount();

	CKDWORD uStride;
	BYTE* uvs = (BYTE*)mesh->GetTextureCoordinatesPtr(&uStride,channel);
	if (!uvs) return CKBR_OK;
	

	// Transfo Matrix creation
	VxMatrix transfoMat;
	if(referential)
	{
		Vx3DMultiplyMatrix(transfoMat, referential->GetInverseWorldMatrix(), ent->GetWorldMatrix());
	} 
	else 
	{
		transfoMat = ent->GetWorldMatrix();
	}


	// Measure BBox in wanted referential, if needed
	if (adjustReferentialToBoundingBox)
	{		
		VxBbox bbox;
		VxVector v;
		int vertexCount = mesh->GetVertexCount();
		for (int vertIndex = 0; vertIndex < verticescount; ++vertIndex)
		{		
			Vx3DMultiplyMatrixVector(&v, transfoMat, (const VxVector *) (vertices + vStride * vertIndex));
			if (vertIndex == 0)
			{
				bbox.SetCorners(v, v);
			}
			else
			{
				bbox.Merge(v);
			}
		}		
		//
		VxVector4 I = transfoMat[0];
		VxVector4 J = transfoMat[1];
		VxVector4 K = transfoMat[2];		
		//
		float dx = bbox.Max.x - bbox.Min.x;
		float dy = bbox.Max.y - bbox.Min.y;
		float dz = bbox.Max.z - bbox.Min.z;
		//
		float invDX = dx ? (1.f / dx) : 0.f;
		float invDY = dy ? (1.f / dy) : 0.f;
		float invDZ = dz ? (1.f / dz) : 0.f;
		//
		I *= invDX;
		J *= invDY;
		K *= invDZ;
		//
		transfoMat[0] = I;
		transfoMat[1] = J;
		transfoMat[2] = K;
		//
		VxVector4 pos = transfoMat[3];
		transfoMat[3].Set(invDX * (pos.x - bbox.Min.x), invDY * (pos.y - bbox.Min.y), invDZ * (pos.z - bbox.Min.z), pos.w);
	}


	Vx2DVector uvOffset(0.0f, 0.0f);
	beh->GetInputParameterValue(InParam_UVOffset, &uvOffset);

	Vx2DVector tiling(1.0f, 1.0f);
	beh->GetInputParameterValue(InParam_UVTile, &tiling);
	
	float globalTiling = 1.f;
	beh->GetInputParameterValue(InParam_GlobalTiling,&globalTiling);
	tiling *= globalTiling;

	///
	// Mapping Referential Transformation
	// Tranform Vertex Position from mesh coordinates system to mapper coordinate system

	// data point to a memory block allocated just once for all DrawPrimitive purpose
	VxDrawPrimitiveData *data = behcontext.CurrentRenderContext->GetDrawPrimitiveStructure(CKRST_DP_TR_VNT,verticescount);		
	
		
	int FaceCount		= mesh->GetFaceCount();
	CKVINDEX* Indices		= mesh->GetFacesIndices();

	
					
	VxVector v[3];
	for (int i=0; i < FaceCount; ++i, Indices += 3)		
	{		
		Vx3DMultiplyMatrixVector(&v[0], transfoMat, (const VxVector *) (vertices + vStride * Indices[0]));
		Vx3DMultiplyMatrixVector(&v[1], transfoMat, (const VxVector *) (vertices + vStride * Indices[1]));
		Vx3DMultiplyMatrixVector(&v[2], transfoMat, (const VxVector *) (vertices + vStride * Indices[2]));		
		//		
		VxVector faceNormal = CrossProduct(v[1] - v[0], v[2] - v[0]);
		// Select cube face that most closely match the triangle normal
		// Then project on that face for mapping		
		if (fabsf(faceNormal.x) > fabsf(faceNormal.y) && fabsf(faceNormal.x) > fabsf(faceNormal.z))
		{
			for (int idx = 0; idx < 3; ++idx)
			{
				if (faceNormal.x > 0.f)
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = v[idx].z * tiling.x + uvOffset.x;
				}
				else
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = 1.f - v[idx].z * tiling.x + uvOffset.x;
				}
				(*(VxUV*) (uvs + uStride * Indices[idx])).v = 1.f - v[idx].y * tiling.y + uvOffset.y;
			}
		}		
		else
		if (fabsf(faceNormal.y) > fabsf(faceNormal.x) && fabsf(faceNormal.y) > fabsf(faceNormal.z))
		{
			for (int idx = 0; idx < 3; ++idx)
			{
				if (faceNormal.y > 0.f)
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = v[idx].z * tiling.x + uvOffset.x;
				}
				else
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = 1.f - v[idx].z * tiling.x + uvOffset.x;
				}
				(*(VxUV*) (uvs + uStride * Indices[idx])).v = v[idx].x * tiling.y + uvOffset.y;
			}
		}
		else
		{
			for (int idx = 0; idx < 3; ++idx)
			{
				if (faceNormal.z < 0.f)
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = v[idx].x * tiling.x + uvOffset.x;
				}
				else
				{
					(*(VxUV*) (uvs + uStride * Indices[idx])).u = 1.f - v[idx].x * tiling.x + uvOffset.x;
				}
				(*(VxUV*) (uvs + uStride * Indices[idx])).v = 1.f - v[idx].y * tiling.y + uvOffset.y;
			}
		}		
	}		
	mesh->MergeIdenticalVertices();
	
	/*
	sprintf(buf, "Entry mesh has %u vertices after box mapping \n", mesh->GetVertexCount());
	OutputDebugString(buf);
	*/
	

	//		
	mesh->UVChanged(channel);

	if (rebuildTangentSpace)
	{
		mesh->SetFlags(mesh->GetFlags() | VXMESH_GENTANSPACE);
	}

	return CKBR_OK;
		  
}


