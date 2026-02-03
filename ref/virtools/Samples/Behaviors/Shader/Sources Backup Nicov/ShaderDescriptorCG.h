/**************************************************************************
/*	File:	ShaderDescriptorCG.h
/*	Author:	Guillaume Caurant
/*																		 	
/*	Virtools SDK 														 	 
/*	Copyright (c) Virtools 2004, All Rights Reserved.					 
/**************************************************************************/
#ifndef ShaderDescriptorCG_H
#define ShaderDescriptorCG_H "$Id:$"

#if (defined(macintosh) && defined (VIRTOOLS_PLAYER)) 
	#define CG_EXPLICIT
	#define CGGL_EXPLICIT
	#include <Cg/cg.h>
	#include <Cg/cgGL.h>
	#include "CgFunctions.h"
#else
	#include <Cg/cg.h>
	#include <Cg/cgGL.h>
#endif
#include "XHashTable.h"

class CachedRenderStateBase;

namespace ShaderDescriptorCG {

	using namespace ShaderDescriptor_Base;

	class ManagerCG;
	class ShaderCG;

	//--- Class Enum (refer to D3DXPT enum)
	enum {
		ParamClassCount = CG_PARAMETERCLASS_OBJECT+1 //D3DXPC_STRUCT+1
	};

	//--- Type Enum (refer to D3DXPT enum)
	enum {
		ParamTypeCount = 19 //D3DXPT_VERTEXFRAGMENT+1
	};

	//--- Structure passed to the Meaning Processing Callback
	struct MeaningProcessingInfo {

		MeaningProcessingInfo();
		MeaningProcessingInfo( CK3dEntity* iEnt, CKMaterial* iMat, CGeffect iFx, CKRenderContext* iRC, ShaderCG* iShader, CKParameter* iParam, int iTechIndex, bool iIsPerPassMeanings) :
		ent(iEnt), mat(iMat), fx(iFx), rc(iRC), shader(iShader), param(iParam), techniqueIndex(iTechIndex), isPerPassMeanings(iIsPerPassMeanings) {};

		CK3dEntity*			ent;
		CKMaterial*			mat;
		CGeffect			fx;
		CKRenderContext*	rc;
		ShaderCG*			shader;
		CKParameter*		param;
		int					techniqueIndex;
		bool				isPerPassMeanings;
	};

	//--- Structure passed to the Meaning Instantiator
	struct MeaningInstantiatorInfo {

		MeaningInstantiatorInfo();

//		MeaningInstantiatorInfo( CGeffect iFx, D3DXHANDLE iHandle, ManagerCG* iSDM, ShaderCG* iShader ) :
//		fx(iFx), h(iHandle), sdm(iSDM), semIndex(Sem_Unknown), shader(iShader), paramIndex(0) {
//		};
		MeaningInstantiatorInfo( CGeffect iFx, ManagerCG* iSDM, ShaderCG* iShader ) :
		fx(iFx), sdm(iSDM), semIndex(Sem_Unknown), shader(iShader), paramIndex(0) {
		};

//		MeaningInstantiatorInfo( CGeffect iFx, D3DXHANDLE iHandle, ManagerCG* iSDM, ShaderCG* iShader,
//			const D3DXPARAMETER_DESC& iParamDesc )
//		{
//			MeaningInstantiatorInfo( iFx, iHandle, iSDM, iShader );
//			paramDesc = iParamDesc;
//		}

		MeaningInstantiatorInfo( CGeffect iFx,ManagerCG* iSDM, ShaderCG* iShader, 
			const CGparameter iParamDesc )
		{
			MeaningInstantiatorInfo( iFx, iSDM, iShader );
			paramDesc = iParamDesc;
		}


		CGeffect			fx;
		void*				h;
		ManagerCG*			sdm;
		ShaderCG*			shader;

		int techniqueCount;

		union {
			int paramIndex;
			int functionIndex;
			int techIndex;
		};

		union {
			CGparameter	paramDesc;
			void*		functionDesc;
			CGtechnique	techDesc;
			CGpass		passDesc;
		};
		union {
			int	semIndex;
		};

	};

	/***************************************************************************
	 __  __                  _
	|  \/  | ___  __ _ _ __ (_)_ __   __ _
	| |\/| |/ _ \/ _` | '_ \| | '_ \ / _` |
	| |  | |  __/ (_| | | | | | | | | (_| |
	|_|  |_|\___|\__,_|_| |_|_|_| |_|\__, |
									  |___/
	***************************************************************************/
	class Meaning {
	public:

		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI ) = 0;

		//D3DXHANDLE m_D3DHandle;
		void*			m_D3DHandle;

		union {
			CGparameter	m_ParamDesc;
			void*		m_FunctionDesc;
			CGtechnique	m_TechDesc;
			CGpass		m_PassDesc;
		};
	};

	/***************************************************************************
	 ____							  
	|  _ \ __ _ _ __ __ _ _ __ ___	  
	| |_) / _` | '__/ _` | '_ ` _ \  
	|  __/ (_| | | | (_| | | | | | | 
	|_|__ \__,_|_|  \__,_|_| |_| |_|  

	**************************************************************************/

	//--------------------------------------------------------------------------------
	//	Standard Param	 (To Derived)
	//--------------------------------------------------------------------------------
	class ParamMeaning : public Meaning {
	public:
		ParamMeaning() : m_Value(0.f, 0.f, 0.f, 1.f), m_BeginShadersCount(0) {}
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI ){};
		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMPI );
		// Returns true if this meaning is a sampler meaning
		virtual bool IsSampler() const { return false; }
		// If this meaning is a sampler, returns true if this sampler has variable texture stage binding
		// for the various passes of a shader (for that reason it will always return false for a single pass shader)
		virtual bool IsPassDependantSampler(int techniqueIndex) const { return false; }

		//--- Convenient Function
		void SetValueByCastingVectorParam( const MeaningProcessingInfo& iMPI, int iInputSize, const void* value );
		void SetValueByMatrix( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueByTranposingMatrix( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueByInversingMatrix( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueByInversingMatrix44( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueByInverseTransposingMatrix( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueByInverseTransposingMatrix44( const MeaningProcessingInfo& iMPI, const VxMatrix& iMatrix );
		void SetValueFromCKTexture( const MeaningProcessingInfo& iMPI, CKTexture* iTex );

		int m_ExpositionType;

		// Caching of vector value
		VxVector4 m_Value;
		DWORD	m_BeginShadersCount;

		// Dependent state assignment
		XArray<CachedRenderStateBase *> m_DependentRenderStates;

		// Mark all the dependent render states as modified
		void TouchDependentRenderStates(const MeaningProcessingInfo& iMPI);		
	};
	


	//--------------------------------------------------------------------------------
	//	NearestLight (Switcher to derive from)
	//--------------------------------------------------------------------------------
	class ParamMeaning_NearestLight : public ParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );

		//--- Methods One Have To Overide
		virtual int GiveStride( const MeaningProcessingInfo& iMPI ) = 0;

		virtual void GiveDefaultValues( const MeaningProcessingInfo& iMPI, 
			void* iTempBuffer, int iFinalArrayCount ) = 0;
		virtual void GiveValue( const MeaningProcessingInfo& iMPI, 
			CKLight& iLight, void* iValueBuf ) = 0;

		//--- Methods To Overide If Needed
		virtual void AssignValues( const MeaningProcessingInfo& iMPI, 
			void* iValueBuf, const int iElemCount );

		int		m_NearestIndex;
		int		m_WantedLightArraySize;
		bool	m_Sort;
		// caching of last values
		XArray<BYTE> m_CachedValues;
	protected:
		//--- Convenient Function
		XArray< CKShaderManager::NearestLight >* 
			_GetLightsArrayRange( const MeaningProcessingInfo& iMII,
			int& oMinLightIndex, 
			int& oMaxLightIndex,
			bool iSort = true );
	};


	//--------------------------------------------------------------------------------
	//	Exposed Standard Params	 (To Derived)
	//--------------------------------------------------------------------------------
	class ExposedParamMeaning : public ParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual ~ExposedParamMeaning();
		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMPI );
		virtual void CopyDefaultValueFromShaderToParamCB( const MeaningProcessingInfo& iMPI );

		CKGUID				m_Guid;
	};

	//--------------------------------------------------------------------------------
	//	Exposed Float Params
	//--------------------------------------------------------------------------------
	class ExposedFloatParamMeaning : public ExposedParamMeaning {
	public:
		ExposedFloatParamMeaning() : m_Value(0.f) {}
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		virtual void CopyDefaultValueFromShaderToParamCB( const MeaningProcessingInfo& iMPI );

		float m_Value;
		
	};

	//--------------------------------------------------------------------------------
	//	Exposed Dword Params
	//--------------------------------------------------------------------------------
	class ExposedDwordParamMeaning : public ExposedParamMeaning {
	public:
		ExposedDwordParamMeaning() : m_Value(0) {}
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		virtual void CopyDefaultValueFromShaderToParamCB( const MeaningProcessingInfo& iMPI );	
		int m_Value;
	};

	//--------------------------------------------------------------------------------
	//	Exposed Vectorizable Param
	//--------------------------------------------------------------------------------
	class ExposedVectorizableParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
	};
	//--------------------------------------------------------------------------------
	//	Exposed 2DVector Param
	//--------------------------------------------------------------------------------
	class Exposed2DVectorParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
	};

	//--------------------------------------------------------------------------------
	//	Exposed XDVector Param
	//--------------------------------------------------------------------------------
	class ExposedXDVectorParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
	};

	//--------------------------------------------------------------------------------
	//	Exposed Array Params
	//--------------------------------------------------------------------------------
	class ExposedArrayParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );

		CKGUID				m_Guid2;
	};

	//--------------------------------------------------------------------------------
	//	Exposed Matrix Params
	//--------------------------------------------------------------------------------
	class ExposedMatrixParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
	};

	//--------------------------------------------------------------------------------
	//	Exposed Texture Params
	//--------------------------------------------------------------------------------
	class ExposedTextureParamMeaning : public ExposedParamMeaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		
		GLuint* m_TexIdPtr;
	};

	/***************************************************************************
	 ____
	|  _ \ __ _ ___ ___
	| |_) / _` / __/ __|
	|  __/ (_| \__ \__ \
	|_|   \__,_|___/___/ 

	***************************************************************************/
	class PassMeaning : public Meaning {
	public:
		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMII );

		XString m_DescStr;
	};


	/***************************************************************************
   _____         _
  |_   _|__  ___| |__
	| |/ _ \/ __| '_ \
	| |  __/ (__| | | |
	|_|\___|\___|_| |_|       

	**************************************************************************/
	class TechMeaning : public Meaning {
	public:

		TechMeaning();
		virtual ~TechMeaning();

		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMII );

		inline int GetPassIndexByName( const char* iPassName )
		{
			int* passMeaningPtr = m_PassIndexFromName.FindPtr( iPassName );
			return passMeaningPtr? *passMeaningPtr:-1;
		}

		bool						m_Validated;
		XString						m_DescStr;
		XArray<PassMeaning*>		m_Passes;
		XHashTable<int, XString>	m_PassIndexFromName;

		enum EMeshOps { 
			MeshOp_None						=	0,
			MeshOp_BuildTangentSpace		=	1,
			MeshOp_RemoveTangentSpace		=	2,
			MeshOp_SetUseColorAndNormal		=	4,
			MeshOp_RemoveUseColorAndNormal	=	8
		};
		int m_MeshOps;
	};


	/***************************************************************************
	 _____    _
	|  ___|__| |_
	| |_ / __| __|
	|  _| (__| |_
	|_|  \___|\__|

	**************************************************************************/
	class FctMeaning : public Meaning {
	public:

		static Meaning* MeaningInstantiator( const MeaningInstantiatorInfo& iMII );
		virtual void ProcessCallBack( const MeaningProcessingInfo& iMPI );
		virtual void PostIntantiationCallBack( const MeaningInstantiatorInfo& iMII );
	};


	/***************************************************************************
	 ____  _               _
	/ ___|| |__   __ _  __| | ___ _ __
	\___ \| '_ \ / _` |/ _` |/ _ \ '__|
	 ___) | | | | (_| | (_| |  __/ |
	|____/|_| |_|\__,_|\__,_|\___|_|   

	***************************************************************************/
	typedef struct samplerRef  {
		GLuint**	TexIdPtrPtr;
		XString		TexName;
	}samplerRef;

	typedef struct textureRef {
		GLuint		TexId;
		GLuint**	TexIdPtrPtr;
	}textureRef;

	typedef Meaning* (*MeaningInstantiatorPtr) ( const MeaningInstantiatorInfo& iMII );

	class ShaderCG {

	public:

		friend class	ManagerCG;
		friend class	TechMeaning;

		ShaderCG();
		~ShaderCG();

		void			Init( ManagerCG* iShaderManager, CGeffect iDxFX, CKRenderContext* iRC, CKShader* iShader );
		void			ExecuteMeanings( MeaningProcessingInfo& iMPI );
		void			ExecutePerPassMeanings( MeaningProcessingInfo& iMPI );

		inline ManagerCG* GetManager(){ return m_SDM; }
		inline CKShader* GetCKShader(){ return m_Shader; }

		inline CKRenderContext* GetRenderContext(){ return m_RC; }

		inline ExposedParamMeaning* GetParamMeaningByName( const XString& iName )
		{
			ExposedParamMeaning** paramMeaningPtr = m_ParamMeaningFromName.FindPtr( iName );
			return paramMeaningPtr? *paramMeaningPtr:NULL;
		}

		inline TechMeaning* GetTechMeaningByName( const XString& iName )
		{
			int techIndex = GetTechIndexByName( iName );
			if( techIndex == -1 ) return NULL;
			return m_Techs[ techIndex ];
		}

		inline int GetTechIndexByName( const XString& iName )
		{
			int* techMeaningPtr = m_TechIndexFromName.FindPtr( iName );
			return techMeaningPtr? *techMeaningPtr:-1;
		}

		inline FctMeaning* GetFctMeaningByName( const char* iName )
		{
			FctMeaning** fctMeaningPtr = m_FctMeaningFromName.FindPtr( iName );
			return fctMeaningPtr? *fctMeaningPtr:NULL;
		}

		inline XArray<ParamMeaning*>& GetParamMeanings(){ return m_Params; }
		inline XArray<ExposedParamMeaning*>& GetExposedParamMeanings(){ return m_ExposedParams; }
		inline XArray<TechMeaning*>& GetTechMeanings(){ return m_Techs; }
		inline XArray<FctMeaning*>& GetFunctMeanings(){ return m_Functs; }

		static Meaning* InstantiateMeaning( MeaningInstantiatorPtr iMiptr, const MeaningInstantiatorInfo& iMPI );
		static Meaning* InstantiateMeaningWithPost( MeaningInstantiatorPtr iMiptr, const MeaningInstantiatorInfo& iMPI );

		XClassArray<samplerRef>				m_Samplers;
		XHashTable<textureRef, const char*>	m_Textures;

		// Map each cg effect parametr to the matching param meaning after it has been built
		typedef XHashTable<class ParamMeaning *, CGparameter> CGParamToMeaningMap;
		CGParamToMeaningMap m_CGParamToMeaning;

	protected:

		void			BuildDescription();
		void			DestroyDescription();

		TechMeaning*	BuildTechMeaning(	MeaningInstantiatorInfo& ioMII );
		ParamMeaning*	BuildParamMeaning(	MeaningInstantiatorInfo& ioMII );
		FctMeaning*		BuildFctMeaning(	MeaningInstantiatorInfo& ioMII );
		PassMeaning*	BuildPassMeaning(	MeaningInstantiatorInfo& ioMII );


		typedef XArray<ParamMeaning*>			perPassSamplers;	// List of samplers that are 'per-pass' for a given technique
																    // (opposed to samplers that are 'per technique').
															        // Samplers that are per pass may be bound to a different texture stage
																    // for different passes and/or may be used only by a subset of the technique passes.
																    // For this reason they need to be setup 'per-pass', because we don't want cgSetPassState
																    // to handle texture setup (that is we did a cgGLSetManageTextureParameters(context, CG_FALSE));
																    // Please note that these pointer are only references to the actual meaning
																    // (delete is called only on m_Params or m_ParamsPerPass)

		XClassArray<perPassSamplers> m_PerTechniquePerPassSamplers; // For each technique, the list of sampler meanings that should be 
																    // set on a 'per-pass' basis
																	

		

		XArray<ParamMeaning*>			m_Params;
		XArray<ParamMeaning*>			m_ParamsPerPass;
		XArray<ExposedParamMeaning*>	m_ExposedParams;
		XArray<TechMeaning*>			m_Techs;
		XArray<FctMeaning*>				m_Functs;

		XHashTable<ExposedParamMeaning*, XString>	m_ParamMeaningFromName;
		XHashTable<int, XString>					m_TechIndexFromName;
		XHashTable<FctMeaning*, XString>			m_FctMeaningFromName;

	protected:

		CGeffect			m_FX;
		ManagerCG*			m_SDM;
		CKRenderContext*	m_RC;
		CKShader*			m_Shader;
	};

	/***************************************************************************
	 __  __
	|  \/  | __ _ _ __   __ _  __ _  ___ _ __
	| |\/| |/ _` | '_ \ / _` |/ _` |/ _ \ '__|
	| |  | | (_| | | | | (_| | (_| |  __/ |
	|_|  |_|\__,_|_| |_|\__,_|\__, |\___|_|
							   |___/
	***************************************************************************/
	class ManagerCG {

	public:

		friend class	ShaderCG;

		ManagerCG();

		void Init( CKContext* iContext );

		inline CKContext* GetCKContext(){ return m_Context; }
		inline CKShaderManager* GetShaderManager(){ return m_ShaderManager; }

		virtual int GetSemanticIndexFromString( XString& iStr );

		void GetSemanticDesc( int iSemanticEnum, XString*& oSemDesc );

		const XClassArray<XString>& GetAnnotationOriginalNames();
		int GetAnnotationIndexFromString( XString& iStr );
		int GetAnnotStrValueIndexFromString( XString& iStr );

		void ExpectingAnnotation( int iAnnotationEnum, int iAnnotationType, void* iValuePtr, bool* iAnnotIsUsedPtr = NULL );
		void ParseExpectedAnnotations( CGeffect iFx, CGannotation iFirstAnnotation );

		const XClassArray<XString>& GetSemanticOriginalNames();

	protected:
		void RegisterSemanticName( int iSemanticEnum, const char* iName, const char* iDesc = NULL );
		void RegisterSemanticDesc( int iSemanticEnum, const char* iDesc );

		void RegisterAnnotationName( int iAnnotationEnum , const char* iName );
		void RegisterAnnotationStringValues( int iAnnotStrEnum , const char* iValue );

		void RegisterParamMeaningForSemantic( int iSemEnum, MeaningInstantiatorPtr iFctPtr );

		void RegisterParamMeaningForClassAndType( int iClass, int iType, MeaningInstantiatorPtr iFctPtr );

		void RegisterFctMeaning(  MeaningInstantiatorPtr iFctPtr );
		void RegisterTechMeaning( MeaningInstantiatorPtr iFctPtr );
		void RegisterPassMeaning( MeaningInstantiatorPtr iFctPtr );
		

	protected:

		struct AnnotationExpected {

			AnnotationExpected()
				: annotEnum( Annot_Unknown ), annotType( AnnotType_Unknown ), 
				valuePtr( NULL ), annotIsUsedPtr( NULL ) {}

				AnnotationExpected( int iAnnotationEnum, int iAnnotationType, void* iValuePtr )
					: annotEnum( iAnnotationEnum ), annotType( iAnnotationType ), 
					valuePtr( iValuePtr ), annotIsUsedPtr( NULL ) {}

					AnnotationExpected( int iAnnotationEnum, int iAnnotationType, void* iValuePtr, bool* iAnnotIsUsedPtr )
						: annotEnum( iAnnotationEnum ), annotType( iAnnotationType ), 
						valuePtr( iValuePtr ), annotIsUsedPtr( iAnnotIsUsedPtr ) {}

						int		annotEnum;
						int		annotType;
						void*	valuePtr;
						bool*	annotIsUsedPtr;
		};

		XArray<AnnotationExpected> m_AnnotationsExpected;

		CKBOOL				m_EverythinghasAlreadyBeenRegistered;
		CKContext*			m_Context;
		CKShaderManager*	m_ShaderManager;

		XHashTable<int, XString>	m_SemanticHash;
		XHashTable<int, XString>	m_AnnotationHash;
		XHashTable<int, XString>	m_AnnotStrHash;

		//--- Same description for all semantic (even synonyms... that's why it's a static array)
		XString						m_SemanticDescString[ShaderDescriptor_Base::SemCount];

		//--- Original Names (use by the Shader Editor)
		XClassArray<XString>		m_AnnotationNameString; 
		XClassArray<XString>		m_SemanticNameString;

		//--- Meaning Instantiators

		XArray<MeaningInstantiatorPtr>	m_MeaningInstantiatorForFunctions;
		XArray<MeaningInstantiatorPtr>	m_MeaningInstantiatorForTechniques;
		XArray<MeaningInstantiatorPtr>	m_MeaningInstantiatorForPasses;

		MeaningInstantiatorPtr m_MeaningInstantiatorForParamBySemantic[SemCount];
		MeaningInstantiatorPtr m_MeaningInstantiatorForParamByClassAndType[ParamClassCount][ParamTypeCount];
			
	};
	

	/***************************************************************************
	  ____                           _            _
	/  ___|___  _ ____   _____ _ __ (_) ___ _ __ | |_
	| |   / _ \| '_ \ \ / / _ \ '_ \| |/ _ \ '_ \| __|
	| |__| (_) | | | \ V /  __/ | | | |  __/ | | | |_
	\____ \___/|_| |_|\_/ \___|_| |_|_|\___|_| |_|\__|
	|  ___|   _ _ __   ___| |_(_) ___  _ __  ___
	| |_ | | | | '_ \ / __| __| |/ _ \| '_ \/ __|
	|  _|| |_| | | | | (__| |_| | (_) | | | \__ \
	|_|   \__,_|_| |_|\___|\__|_|\___/|_| |_|___/

	***************************************************************************/

#ifdef macintosh
//--------------------------------------------------------------------------------
#define Instantiate_Meaning_With_PostCG( meaningClass, iMII ) \
	ShaderDescriptorCG::ShaderCG::InstantiateMeaningWithPost( meaningClass::MeaningInstantiator, iMII );

//--------------------------------------------------------------------------------
#define Instantiate_MeaningCG( meaningClass, iMII ) \
	ShaderDescriptorCG::ShaderCG::InstantiateMeaning( meaningClass::MeaningInstantiator, iMII );

//--------------------------------------------------------------------------------
#define RegisterMeaningBySemanticCG( sem, meaningClass ) \
	this->RegisterParamMeaningForSemantic( sem, meaningClass::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningByClassAndTypeCG( clas, typ, meaningClass ) \
	this->RegisterParamMeaningForClassAndType( clas, typ, meaningClass::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningByTypeCG( typ, meaningClass ) \
	this->RegisterParamMeaningForType( typ, meaningClass::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForTechCG( meaningClass ) \
	this->RegisterTechMeaning( meaningClass::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForPassCG( meaningClass ) \
	this->RegisterPassMeaning( meaningClass::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForFctCG( meaningClass ) \
	this->RegisterFctMeaning( meaningClass::MeaningInstantiator );

#else

//--------------------------------------------------------------------------------
#define Instantiate_Meaning_With_PostCG( meaningClass, iMII ) \
	ShaderDescriptorCG::ShaderCG::InstantiateMeaningWithPost( meaningClass##::MeaningInstantiator, iMII );

//--------------------------------------------------------------------------------
#define Instantiate_MeaningCG( meaningClass, iMII ) \
	ShaderDescriptorCG::ShaderCG::InstantiateMeaning( meaningClass##::MeaningInstantiator, iMII );

//--------------------------------------------------------------------------------
#define RegisterMeaningBySemanticCG( sem, meaningClass ) \
	this->RegisterParamMeaningForSemantic( sem, meaningClass##::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningByClassAndTypeCG( clas, typ, meaningClass ) \
	this->RegisterParamMeaningForClassAndType( clas, typ, meaningClass##::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningByTypeCG( typ, meaningClass ) \
	this->RegisterParamMeaningForType( typ, meaningClass##::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForTechCG( meaningClass ) \
	this->RegisterTechMeaning( meaningClass##::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForPassCG( meaningClass ) \
	this->RegisterPassMeaning( meaningClass##::MeaningInstantiator );

//--------------------------------------------------------------------------------
#define RegisterMeaningForFctCG( meaningClass ) \
	this->RegisterFctMeaning( meaningClass##::MeaningInstantiator );
#endif
//--------------------------------------------------------------------------------
#define CLASSIC_INSTANTIATOR_DEFINITION_CG( meaningClass ) \
	Meaning* \
	meaningClass::MeaningInstantiator( const MeaningInstantiatorInfo& iMII ){ \
	meaningClass* inst = new meaningClass; \
	return inst; \
	}

//--------------------------------------------------------------------------------
#define CLASSIC_INSTANTIATOR_DEF_INSIDE_CG( meaningClass ) \
	static Meaning* \
	MeaningInstantiator( const MeaningInstantiatorInfo& iMII ){ \
	meaningClass* inst = new meaningClass; \
	return inst; \
	}

}
#endif


