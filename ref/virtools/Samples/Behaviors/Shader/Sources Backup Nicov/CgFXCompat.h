///////////////////////////////////////////////////////////////////////////
//	File : RCKShaderCG.h												 //
//	Author : Florian Delizy												 //	
//																		 //	
//	Virtools SDK : Implementation of CG shaders							 //	
//  Provides backward compatibility from the CgFX 1.2.1 to CgFX 1.1		 //
//																		 // 
//	Copyright (c) Virtools 2003, All Rights Reserved.					 //
///////////////////////////////////////////////////////////////////////////

#ifndef __CGFXCOMPAT_H__
#define __CGFXCOMPAT_H__

#include <CgFX/ICgFXEffect.h>

#include <CKAll.h>

// CgFX Compatibility header, created to have backward compatibility

// Uncomment this to compile with an earlier version of CgFX (> 1.1)
#define USE_CGFX_121

#ifndef USE_CGFX_121

	typedef char * CGFXHANDLE;

	// Use to check relatively to mini maxi of object types in the enum
	#define CgFXPT_TEXTURE2D CgFXPT_TEXTURE			
	#define CgFXPT_SAMPLER1D CgFXPT_VERTEXSHADER 
	
	enum CgFXPARAMETERCLASS {
		CgFXPC_SCALAR,
		CgFXPC_VECTOR,
		CgFXPC_MATRIX_ROWS,
		CgFXPC_MATRIX_COLUMNS,
		CgFXPC_OBJECT,
		CgFXPC_STRUCT,

		CgFXPC_FORCE_DWORD      = 0x7fffffff
	};
	
	typedef enum CgFXPARAMETERCLASS CgFXPARAMETERCLASS;

#endif


//
// Helper class for managing parameters of shaders, redirect everything to 
// CgFX 1.2.1 toolkit if present (inline), do it itself if not
//

class CgFXEffectHelper
{
	private :

		ICgFXEffect * m_Effect;

		#ifndef USE_CGFX_121
		
			// structure used as pair
			typedef struct Pair
			{
				XString string;
				CGFXHANDLE handle;

				Pair& operator=(const Pair& src)
				{
					handle = src.handle;
					string = src.string;
					return *this;
				}

				Pair(void)
				{
					handle = NULL;
					string = "";
				}

				Pair (const XString & str, CGFXHANDLE h)
				{
					string = str;
					handle = h;
				}
			} Pair;

			XArray<Pair> m_names;      // Table id -> name
			XArray<Pair> m_semantics;  // Table id -> semantics
		#endif

		void _ParseParams(void);

	public :
		CgFXEffectHelper(ICgFXEffect * iEffect);
		~CgFXEffectHelper(void);

		#ifndef USE_CGFX_121
			CGFXHANDLE GetParameterBySemantic(const XString & semantic);
		#else
			inline CGFXHANDLE GetParameterBySemantic(const XString & semantic)
			{
				return m_Effect->GetParameterBySemantic(NULL, semantic.CStr());
			}
		#endif
			
		// Get the Handle to the parameter given its ID
		inline CGFXHANDLE GetParameterByID(UINT id)
		{
			#ifdef USE_CGFX_121
				return m_Effect->GetParameter(NULL, id);
			#else
				return (CGFXHANDLE) id;
			#endif
		}


		#ifndef USE_CGFX_121
			CGFXHANDLE GetParameterByName( const XString name);
		#else
			CGFXHANDLE GetParameterByName( const XString & name)
			{
				return m_Effect->GetParameterByName(NULL, name.CStr());
			}
		#endif
};



// Class helper container for the backward compatibility functions

class CgFXCompat
{
	private :
		// Container should not be instanciated
		CgFXCompat(void) {}


	public :

		// Those methods are useless in CgFX 1.2.x since values are present in CgFXPARAMETER_DESC

		static inline CgFXPARAMETERCLASS GetParamClass(const CgFXPARAMETER_DESC * const Param);
		static inline UINT GetNbRows(const CgFXPARAMETER_DESC * const Param);
		static inline UINT GetNbCols(const CgFXPARAMETER_DESC * const Param);
		static inline UINT GetNbElements(const CgFXPARAMETER_DESC * const Param);

		// GetParameterBySemantic is provided here as example, should use the CgFXEffectHelper instead

		static inline CGFXHANDLE GetParameterBySemantic(ICgFXEffect * fx, const XString & semantic);

	

		
};

// Return a pointer to the parameter given its semantic
// provied as example, should not be used since it call CgFX Framework to parse it one 
// by one (slow)
//
// fx : the effect
// semantic : the semantic looked for
	
CGFXHANDLE CgFXCompat::GetParameterBySemantic(ICgFXEffect * fx, const XString & semantic)
{

	CgFXEFFECT_DESC fxDesc;

	if (fx && semantic.Length() != 0) 
	{	
		if ( SUCCEEDED( fx->GetDesc(&fxDesc) ) )
		{
			for (UINT i = 0; i < fxDesc.Parameters; i++)
			{
				CgFXPARAMETER_DESC	pDesc;
				fx->GetParameterDesc((CGFXHANDLE) i, &pDesc);
				if ( semantic.ICompare(XString(pDesc.Semantic)) == 0 )
					return (CGFXHANDLE) i;
			}
			
		}
	}
	return NULL;
}


// Return the Class of the parameter, based on the dimensions and the type
// params :
//    Param : the parameter desc pointer 

CgFXPARAMETERCLASS CgFXCompat::GetParamClass(const CgFXPARAMETER_DESC * const Param)
{
	// Using CgFX 1.2.1 Toolkit, this is provided as member of the¨CgFXPARAMETER_DESC
	#ifdef USE_CGFX_121
		return Param->Class;
	#else

		// if the property is not defined in the description, we have to guess from the
		// type and the dimensions properties.
		//
		// CgFX_MATRIX_COLUMS is not handled since it is never bounded in the application
		// CgFX_STRUCT is not handled too, since it is never used ... 

	switch (Param->Type)
	{

		// TEXTURE Objects are OBJECTS
		case CgFXPT_CUBETEXTURE :
		case CgFXPT_VOLUMETEXTURE :
		case CgFXPT_TEXTURE : 
			return CgFXPC_OBJECT;
			break;

		case CgFXPT_DWORD :
		case CgFXPT_BOOL  :
		case CgFXPT_FLOAT :
		case CgFXPT_INT	  :
			{
				int dimCnt = 0;
				// if the size in bytes is a DWORD, then it must be a scalar
				if (Param->Bytes == 4) return CgFXPC_SCALAR; 

				
				// To check 
				
				for (int i = 0; i < CGFX_MAX_DIMENSIONS; i++)
					if(Param->Dimension[i] > 0) dimCnt++;

				if (dimCnt == 1) return CgFXPC_VECTOR;
				if (dimCnt > 1)  return CgFXPC_MATRIX_ROWS;
			}
			break;

	}



	return CgFXPC_SCALAR;

	#endif
}


//---------------------------------------------------------------------------//
//							inline functions
//---------------------------------------------------------------------------//


// Return the number of rows in the parameter
//
// Param : the pointer to the parameter description

UINT CgFXCompat::GetNbRows(const CgFXPARAMETER_DESC * const Param)
{
	#ifdef USE_CGFX_121
		return Param->Rows;
	#else
		return Param->Dimension[1];
	#endif
}


// Return the number of columns in the parameter
//
// Param : the pointer to the description of the parameter

UINT CgFXCompat::GetNbCols(const CgFXPARAMETER_DESC * const Param)
{
	#ifdef USE_CGFX_121
		return Param->Columns;
	#else
		return Param->Dimension[0];
	#endif
}



// Return the amount of elements present in the param
// Curently only work with Arrays, vectors and matrices
//
// Param : the pointer to the description of the parameter

UINT CgFXCompat::GetNbElements(const CgFXPARAMETER_DESC * const Param)
{

	#ifdef USE_CGFX_121
		return Param->Elements;
	#else

		// Type checking (only usefull for debug ...)
		XASSERT (Param->Type != CgFXPT_CUBETEXTURE);
		XASSERT (Param->Type != CgFXPT_TEXTURE);
		XASSERT (Param->Type != CgFXPT_PIXELSHADER);
		XASSERT (Param->Type != CgFXPT_STRING);	
		XASSERT (Param->Type != CgFXPT_STRUCT);	
		XASSERT (Param->Type != CgFXPT_UNKNOWN);	

		return Param->Bytes / sizeof (DWORD);

	#endif
}






#endif // #ifndef __CGFXCOMPAT_H__