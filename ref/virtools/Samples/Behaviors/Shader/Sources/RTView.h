#ifndef RTVIEW_H
#define RTVIEW_H

#ifdef _XBOX
	#if _XBOX_VER<200
		#include "..\..\..\Render Engines\CKDX8Rasterizer\CKDX8Rasterizer.h"
	#endif
#endif

#define CKPGUID_RTVIEW				CKGUID(0x4bdd6673,0x52122cdd)

//-----------------------------------------------------------------------------
#define CKOGUID_SETRTVIEW				CKGUID(0x1bdb0012,0x053a3702)
#define CKOGUID_GETRECTANGLE			CKGUID(0x3c186582,0x58a6392a)
#define CKOGUID_GETTEXCOORDS			CKGUID(0x38a95e46,0x3aa2239b)
#define CKOGUID_GETTEXELSIZE			CKGUID(0x5d4a02f9,0x270b6d5a)
#define CKOGUID_GETTEXTURE 				CKGUID(0x0f9e4f74,0x0d14175e)

//-----------------------------------------------------------------------------
struct	RTView
{
	CKTexture	*tex;
	VxRect		rect;

	RTView() : tex(NULL) {}	
	RTView(CKParameter* p)
	{
		if( !p ){
			tex = NULL;
			rect.SetDimension(0,0,0,0);
			return;
		}
		CKStructHelper rtvparam(p);
		tex = (CKTexture *)rtvparam[0]->GetValueObject();
		rtvparam[1]->GetValue(&rect);
	}	
	VxRect	GetRectangleTexCoords(float texelOffset)
	{
		if (!tex)
			return VxRect(0, 0, 1, 1);

		VxImageDescEx	imgdesc;
		tex->GetImageDesc(imgdesc);				

		float tx = 1.0f / imgdesc.Width;
		float ty = 1.0f / imgdesc.Height;

		// Add possible texel offset of 0.5f to ensure proper sampling at texel center with D3D
		return VxRect(
			(rect.left + texelOffset) * tx,
			(rect.top + texelOffset) * ty,
			(rect.right + texelOffset) * tx,
			(rect.bottom + texelOffset) * ty
			);
	}
	Vx2DVector	GetTexelSize()
	{
		if (!tex)
			return Vx2DVector(0, 0);

		float tx; 
		float ty;
#ifdef XBOX1
		CKDX8TextureDesc* tdesc = (CKDX8TextureDesc*) tex->GetRstTextureObject();
		
		if(tdesc && tdesc->DxTexture){
			D3DSURFACE_DESC desc;
			tdesc->DxTexture->GetLevelDesc(0,&desc);
			if(VxIsSwizzledFormat(desc.Format)){
				tx = 1.0f / desc.Width;
				ty = 1.0f / desc.Height;				
			}else{
				tx = 1.0f;
				ty = 1.0f;				
			}			
		}
		else
#endif
		{
			VxImageDescEx	imgdesc;
			tex->GetImageDesc(imgdesc);
			tx = 1.0f / imgdesc.Width;
			ty = 1.0f / imgdesc.Height;
		}		
		return Vx2DVector(tx, ty);
	}
	bool	IsFullScreen() const
	{
		return (!tex && rect.IsNull());
	}
};
void	_PopCreateRenderTargetView(CKContext* context, 
	CKParameterOut* res, CKParameterIn* p1, CKParameterIn* p2)
;

void	_PopGetTexture(CKContext* context, 
	CKParameterOut* res, CKParameterIn* p1, CKParameterIn* p2);


void	_PopGetTexelSize(CKContext* context, 
	CKParameterOut* res, CKParameterIn* p1, CKParameterIn* p2);


void	_PopGetRectangle(CKContext* context, 
	CKParameterOut* res, CKParameterIn* p1, CKParameterIn* p2);

void	_PopGetRectangleTexcoords(CKContext* context, 
	CKParameterOut* res, CKParameterIn* p1, CKParameterIn* p2);


#endif
