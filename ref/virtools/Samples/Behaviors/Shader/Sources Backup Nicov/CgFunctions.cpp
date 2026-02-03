

#define CG_EXPLICIT
#define CGGL_EXPLICIT
#include <Cg/cg.h>
#include <Cg/cgGL.h>

CFBundleRef CgFramework = NULL;


CGcontext		(*cgCreateContext)(void) = NULL; 
void			(*cgDestroyContext)(CGcontext ctx) = NULL; 	
//States 	
void			(*cgGLRegisterStates)(CGcontext) = NULL;
// Errors
CGerror			(*cgGetError)(void) = NULL;
const char *	(*cgGetErrorString)(CGerror error) = NULL;
const char *	(*cgGetLastListing)(CGcontext ctx) = NULL;
void			(*cgSetErrorCallback)(CGerrorCallbackFunc func) = NULL;
// Profiles
CGprofile		(*cgGLGetLatestProfile)(CGGLenum profile_type) = NULL;
// Effects
CGeffect		(*cgCreateEffect)(CGcontext, const char *code, const char **args) = NULL;
void			(*cgDestroyEffect)(CGeffect) = NULL;
//Passe
CGpass			(*cgGetFirstPass)(CGtechnique) = NULL;
CGpass			(*cgGetNextPass)(CGpass) = NULL;
void			(*cgSetPassState)(CGpass) = NULL;
void			(*cgResetPassState)(CGpass) = NULL;
const char *	(*cgGetPassName)(CGpass) = NULL; 
//Technique
CGtechnique		(*cgGetFirstTechnique)(CGeffect) = NULL;
CGtechnique		(*cgGetNamedTechnique)(CGeffect, const char *name) = NULL;
const char *	(*cgGetTechniqueName)(CGtechnique) = NULL;
const char *	(*cgGetParameterName)(CGparameter param) = NULL;
CGbool			(*cgIsTechniqueValidated)(CGtechnique) = NULL;
CGannotation	(*cgGetFirstTechniqueAnnotation)(CGtechnique) = NULL;
CGtechnique		(*cgGetNextTechnique)(CGtechnique) = NULL;
CGbool			(*cgValidateTechnique)(CGtechnique) = NULL;
//Parameters
//set
void			(*cgSetMatrixParameterfr)(CGparameter param, const float *matrix) = NULL;
void			(*cgSetParameter1i)(CGparameter param, int x) = NULL;
void			(*cgGLSetParameter3f)(CGparameter param, float x, float y, float z) = NULL;
void			(*cgGLSetParameter4f)(CGparameter param, float x, float y, float z, float w) = NULL;
void			(*cgGLSetParameter1fv)(CGparameter param, const float *v) = NULL;
void			(*cgSetParameter3fv)(CGparameter param, const float *v) = NULL;
void			(*cgSetParameter4fv)(CGparameter param, const float *v) = NULL;
void			(*cgGLSetParameterArray1f)(CGparameter param,long offset,long nelements, const float *v) = NULL;
void			(*cgGLSetParameterArray2f)(CGparameter param,long offset,long nelements, const float *v) = NULL;
void			(*cgGLSetParameterArray3f)(CGparameter param,long offset,long nelements, const float *v) = NULL;
void			(*cgGLSetParameterArray4f)(CGparameter param,long offset,long nelements, const float *v) = NULL;
void			(*cgGLSetMatrixParameterArrayfr)(CGparameter param,long offset,long nelements, const float *matrices) = NULL;
void			(*cgGLSetTextureParameter)(CGparameter param, GLuint texobj) = NULL;
//get
const char *	(*cgGetStringParameterValue)(CGparameter param) = NULL;
CGparameterclass(*cgGetParameterClass)(CGparameter param) = NULL;
void			(*cgSetStringParameterValue)(CGparameter param, const char *str) = NULL;
void			(*cgGLGetParameter3f)(CGparameter param, float *v) = NULL;
void			(*cgGLGetParameter4f)(CGparameter param, float *v) = NULL;
void			(*cgGLSetParameter3fv)(CGparameter param, const float *v) = NULL;
void			(*cgGLSetParameter4fv)(CGparameter param, const float *v) = NULL;
void			(*cgGetMatrixParameterfr)(CGparameter param, float *matrix) = NULL;
CGparameter		(*cgGetArrayParameter)(CGparameter aparam, int index) = NULL;
int				(*cgGetParameterValueic)(CGparameter param, int n, int *vals) = NULL;
int				(*cgGetArrayTotalSize)(CGparameter param) = NULL;
CGtype			(*cgGetParameterType)(CGparameter param) = NULL;
CGtype			(*cgGetParameterBaseType)(CGparameter param) = NULL;
int				(*cgGetParameterRows)(CGparameter param) = NULL;
int				(*cgGetParameterColumns)(CGparameter param) = NULL;

// Annotation
 const float *	(*cgGetFloatAnnotationValues)(CGannotation, int *nvalues) = NULL;
 const int *	(*cgGetIntAnnotationValues)(CGannotation, int *nvalues) = NULL;
 const char *	(*cgGetStringAnnotationValue)(CGannotation) = NULL;
 const CGbool *	(*cgGetBoolAnnotationValues)(CGannotation, int *nvalues) = NULL;
 const int *	(*cgGetBooleanAnnotationValues)(CGannotation, int *nvalues) = NULL;

CGparameter		(*cgGetTextureStateAssignmentValue)(CGstateassignment) = NULL;
CGstateassignment(*cgGetFirstSamplerStateAssignment)(CGparameter) = NULL;
CGstateassignment(*cgGetNextStateAssignment)(CGstateassignment) = NULL;
void			(*cgGLSetupSampler)(CGparameter param, GLuint texobj) = NULL;
CGparameter		(*cgGetFirstEffectParameter)(CGeffect) = NULL;
CGparameter		(*cgGetNextParameter)(CGparameter current) = NULL;
const char *	(*cgGetParameterSemantic)(CGparameter param) = NULL;
const char *	(*cgGetAnnotationName)(CGannotation) = NULL;
CGtype			(*cgGetAnnotationType)(CGannotation) = NULL;
CGannotation	(*cgGetNextAnnotation)(CGannotation) = NULL;

//Program
void			(*cgEvaluateProgram)(CGprogram, float *, int ncomps, int nx, int ny, int nz) = NULL;
void			(*cgDestroyProgram)(CGprogram program) = NULL; 
CGprogram		(*cgCreateProgramFromEffect)(CGeffect effect, CGprofile profile, const char *entry,const char **args) = NULL;
CGannotation	(*cgGetFirstParameterAnnotation)(CGparameter) = NULL;

//ShaderDescriptorCG
void			(*cgGLSetMatrixParameterfr)(CGparameter param,const float *matrix) = NULL;
void			(*cgGLSetStateMatrixParameter)(CGparameter param, CGGLenum matrix,CGGLenum transform) = NULL;
void			(*cgGLSetParameter1f)(CGparameter param, float x) = NULL;
void			(*cgGLGetParameter1f)(CGparameter param, float *v) = NULL;

CGprogram	(*cgGetFirstProgram)(CGcontext context);
CGprogram	(*cgGetNextProgram)(CGprogram program);
CGbool		(*cgIsProgramCompiled)(CGprogram program);
const char* (*cgGetProgramString)(CGprogram program,CGenum cgenum);


inline void* _GetRoutine(CFBundleRef Framework, char* iSymbol)
{
	if (Framework == NULL) return NULL;	
	CFStringRef str = CFStringCreateWithCString(kCFAllocatorDefault, iSymbol, kCFStringEncodingMacRoman);
	void* routine = CFBundleGetFunctionPointerForName(Framework, str);
	CFRelease(str);
	return routine;
}	

bool LoadCgFrameworkBundle()
{
	bool Result=true;
	if (cgCreateContext!=NULL)
		return true;
	
	CFURLRef bundleURL = CFURLCreateWithFileSystemPath(kCFAllocatorSystemDefault, CFSTR("/Library/Internet\ Plug-Ins/NPVirtools.plugin/Contents/Frameworks/Cg.framework"), kCFURLPOSIXPathStyle,false);

	CgFramework = CFBundleCreate(kCFAllocatorSystemDefault, bundleURL);
	if (CgFramework == nil)
		return false;

	if (Result)
	    if ( ! CFBundleLoadExecutable( CgFramework ) )
			return false;

	if (bundleURL != nil) 
		CFRelease(bundleURL);
		


	cgCreateContext		= (CGcontext(*)(void))					_GetRoutine(CgFramework,"cgCreateContext"); 
	cgSetErrorCallback  = (void(*)(CGerrorCallbackFunc func))	_GetRoutine(CgFramework,"cgSetErrorCallback");	
	cgDestroyContext	= (void(*)(CGcontext ctx))				_GetRoutine(CgFramework,"cgDestroyContext"); 	
	
	//States 	
	cgGLRegisterStates  = (void(*)(CGcontext))					_GetRoutine(CgFramework,"cgGLRegisterStates");
	
	// Errors
	cgGetError			= (CGerror(*)(void))					_GetRoutine(CgFramework,"cgGetError");
	cgGetErrorString	= (const char *	(*)(CGerror error))		_GetRoutine(CgFramework,"cgGetErrorString");
	cgGetLastListing	= (const char *	(*)(CGcontext ctx))		_GetRoutine(CgFramework,"cgGetLastListing");
	cgSetErrorCallback  = (void(*)(CGerrorCallbackFunc func))	_GetRoutine(CgFramework,"cgSetErrorCallback");	
	
	// Profiles
	cgGLGetLatestProfile = (CGprofile(*)(CGGLenum profile_type))_GetRoutine(CgFramework,"cgGLGetLatestProfile");
	
	// Effects
	cgCreateEffect		= (CGeffect(*)(CGcontext, const char *code, const char **args))_GetRoutine(CgFramework,"cgCreateEffect");
	cgDestroyEffect		= (void(*)(CGeffect))					_GetRoutine(CgFramework,"cgDestroyEffect");
	
	//Passe
	cgGetFirstPass		= (CGpass(*)(CGtechnique))				_GetRoutine(CgFramework,"cgGetFirstPass");
	cgGetNextPass		= (CGpass(*)(CGpass))					_GetRoutine(CgFramework,"cgGetNextPass");
	cgSetPassState		= (void(*)(CGpass))						_GetRoutine(CgFramework,"cgSetPassState");
	cgResetPassState	= (void(*)(CGpass))						_GetRoutine(CgFramework,"cgResetPassState");
	cgGetPassName		= (const char *(*)(CGpass))				_GetRoutine(CgFramework,"cgGetPassName"); 
	
	
	//Technique
	cgGetFirstTechnique	= ( CGtechnique	(*)(CGeffect))						_GetRoutine(CgFramework,"cgGetFirstTechnique");
	cgGetNamedTechnique	= ( CGtechnique	(*)(CGeffect, const char *name))	_GetRoutine(CgFramework,"cgGetNamedTechnique");
	cgGetTechniqueName	= ( const char *(*)(CGtechnique))					_GetRoutine(CgFramework,"cgGetTechniqueName");
	cgGetParameterName	= ( const char *(*)(CGparameter param))				_GetRoutine(CgFramework,"cgGetParameterName");
	cgIsTechniqueValidated			= ( CGbool(*)(CGtechnique))				_GetRoutine(CgFramework,"cgIsTechniqueValidated");
	cgGetFirstTechniqueAnnotation	= ( CGannotation(*)(CGtechnique))		_GetRoutine(CgFramework,"cgGetFirstTechniqueAnnotation");
	cgGetNextTechnique	= ( CGtechnique	(*)(CGtechnique))					_GetRoutine(CgFramework,"cgGetNextTechnique");
	cgValidateTechnique	= ( CGbool(*)(CGtechnique))							_GetRoutine(CgFramework,"cgValidateTechnique");
	
	//Parameters
	//set
	cgSetMatrixParameterfr	= (void(*)(CGparameter param, const float *matrix))			_GetRoutine(CgFramework,"cgSetMatrixParameterfr");	
	cgSetParameter1i		= (void(*)(CGparameter param, int x))						_GetRoutine(CgFramework,"cgSetParameter1i");
	cgGLSetParameter3f		= (void(*)(CGparameter param, float x, float y, float z))	_GetRoutine(CgFramework,"cgGLSetParameter3f");
	cgGLSetParameter1fv		= (void(*)(CGparameter param, const float *v))				_GetRoutine(CgFramework,"cgGLSetParameter1fv");
	cgSetParameter3fv		= (void(*)(CGparameter param, const float *v))				_GetRoutine(CgFramework,"cgSetParameter3fv");
	cgSetParameter4fv		= (void(*)(CGparameter param, const float *v))				_GetRoutine(CgFramework,"cgSetParameter4fv");
	cgGLSetParameterArray1f= ( void(*)(CGparameter param,long offset,long nelements, const float *v))_GetRoutine(CgFramework,"cgGLSetParameterArray1f");
	cgGLSetParameterArray2f= ( void(*)(CGparameter param,long offset,long nelements, const float *v))_GetRoutine(CgFramework,"cgGLSetParameterArray2f");
	cgGLSetParameterArray3f= ( void(*)(CGparameter param,long offset,long nelements, const float *v))_GetRoutine(CgFramework,"cgGLSetParameterArray3f");
	cgGLSetParameterArray4f= ( void(*)(CGparameter param,long offset,long nelements, const float *v))_GetRoutine(CgFramework,"cgGLSetParameterArray4f");
	
	cgGLSetMatrixParameterArrayfr= ( void(*)(CGparameter param,long offset,long nelements, const float *matrices))_GetRoutine(CgFramework,"cgGLSetMatrixParameterArrayfr");
	
	cgGLSetTextureParameter	= ( void(*)(CGparameter param, GLuint texobj))		_GetRoutine(CgFramework,"cgGLSetTextureParameter");
	
	
	//get
	cgGetStringParameterValue= ( const char *(*)(CGparameter param))			_GetRoutine(CgFramework,"cgGetStringParameterValue");
	cgGetParameterClass		= ( CGparameterclass(*)(CGparameter param))			_GetRoutine(CgFramework,"cgGetParameterClass");
	
	
	
	cgSetStringParameterValue= (void(*)(CGparameter param, const char *str))	_GetRoutine(CgFramework,"cgSetStringParameterValue");
	cgGLGetParameter3f		= (void(*)(CGparameter param, float *v))			_GetRoutine(CgFramework,"cgGLGetParameter3f");
	cgGLGetParameter4f		= (void(*)(CGparameter param, float *v))			_GetRoutine(CgFramework,"cgGLGetParameter4f");
	cgGLSetParameter3fv		= (void(*)(CGparameter param, const float *v))		_GetRoutine(CgFramework,"cgGLSetParameter3fv");
	cgGLSetParameter4fv		= (void(*)(CGparameter param, const float *v))		_GetRoutine(CgFramework,"cgGLSetParameter4fv");
	
	cgGetMatrixParameterfr	= (void(*)(CGparameter param, float *matrix))		_GetRoutine(CgFramework,"cgGetMatrixParameterfr");
	
	cgGetArrayParameter		= (CGparameter	(*)(CGparameter aparam, int index))	_GetRoutine(CgFramework,"cgGetArrayParameter");
	
	cgGetParameterValueic	= (int(*)(CGparameter param, int n, int *vals))	_GetRoutine(CgFramework,"cgGetParameterValueic");
	
	cgGetArrayTotalSize		= (int(*)(CGparameter param))		_GetRoutine(CgFramework,"cgGetArrayTotalSize");
	cgGetParameterType		= (CGtype(*)(CGparameter param))	_GetRoutine(CgFramework,"cgGetParameterType");
	cgGetParameterBaseType	= (CGtype(*)(CGparameter param))	_GetRoutine(CgFramework,"cgGetParameterBaseType");
	cgGetParameterRows		= (int(*)(CGparameter param))		_GetRoutine(CgFramework,"cgGetParameterRows");
	cgGetParameterColumns	= (int(*)(CGparameter param))		_GetRoutine(CgFramework,"cgGetParameterColumns");
	
	// Annotation
	cgGetFloatAnnotationValues		= ( const float *(*)(CGannotation, int *nvalues))	_GetRoutine(CgFramework,"cgGetFloatAnnotationValues");
	cgGetIntAnnotationValues		= ( const int *(*)(CGannotation, int *nvalues))		_GetRoutine(CgFramework,"cgGetIntAnnotationValues");
	cgGetStringAnnotationValue		= ( const char *	(*)(CGannotation))				_GetRoutine(CgFramework,"cgGetStringAnnotationValue");
	cgGetBoolAnnotationValues		= ( const CGbool *(*)(CGannotation, int *nvalues))	_GetRoutine(CgFramework,"cgGetBoolAnnotationValues");
	cgGetBooleanAnnotationValues	= ( const int *(*)(CGannotation, int *nvalues))		_GetRoutine(CgFramework,"cgGetBooleanAnnotationValues");
	
	cgGetTextureStateAssignmentValue= (CGparameter(*)(CGstateassignment))			_GetRoutine(CgFramework,"cgGetTextureStateAssignmentValue");
	cgGetFirstSamplerStateAssignment= (CGstateassignment(*)(CGparameter))			_GetRoutine(CgFramework,"cgGetFirstSamplerStateAssignment");
	cgGetNextStateAssignment		= (CGstateassignment(*)(CGstateassignment))		_GetRoutine(CgFramework,"cgGetNextStateAssignment");
	cgGLSetupSampler				= (void(*)(CGparameter param, GLuint texobj))	_GetRoutine(CgFramework,"cgGLSetupSampler");
	cgGetFirstEffectParameter		= ( CGparameter(*)(CGeffect))					_GetRoutine(CgFramework,"cgGetFirstEffectParameter");
	cgGetNextParameter				= ( CGparameter(*)(CGparameter current))		_GetRoutine(CgFramework,"cgGetNextParameter");
	cgGetParameterSemantic			= ( const char *(*)(CGparameter param))			_GetRoutine(CgFramework,"cgGetParameterSemantic");
	cgGetAnnotationName				= ( const char *(*)(CGannotation))				_GetRoutine(CgFramework,"cgGetAnnotationName");
	cgGetAnnotationType				= ( CGtype(*)(CGannotation))					_GetRoutine(CgFramework,"cgGetAnnotationType");
	cgGetNextAnnotation				= ( CGannotation(*)(CGannotation))				_GetRoutine(CgFramework,"cgGetNextAnnotation");
	
	//Program
	cgEvaluateProgram		= ( void(*)(CGprogram, float *, int ncomps, int nx, int ny, int nz))	_GetRoutine(CgFramework,"cgEvaluateProgram");
	cgDestroyProgram		= ( void(*)(CGprogram program))											_GetRoutine(CgFramework,"cgDestroyProgram"); 
	cgCreateProgramFromEffect= ( CGprogram	(*)(CGeffect effect, CGprofile profile, const char *entry,const char **args))	_GetRoutine(CgFramework,"cgCreateProgramFromEffect");
	
	
	cgGetFirstParameterAnnotation= ( CGannotation (*)(CGparameter))		_GetRoutine(CgFramework,"cgGetFirstParameterAnnotation");

	cgGetFirstProgram	= ( CGprogram	(*)(CGcontext context))	_GetRoutine(CgFramework,"cgGetFirstProgram");
	cgGetNextProgram	= ( CGprogram	(*)(CGprogram program))	_GetRoutine(CgFramework,"cgGetNextProgram");
	cgIsProgramCompiled	= ( CGbool		(*)(CGprogram program))	_GetRoutine(CgFramework,"cgIsProgramCompiled");
	cgGetProgramString =  (const char * (*)(CGprogram program,CGenum cgenum))	_GetRoutine(CgFramework,"cgGetProgramString");

	//ShaderDescriptorCG
	cgGLSetMatrixParameterfr	= ( void(*)(CGparameter param,const float *matrix))					_GetRoutine(CgFramework,"cgGLSetMatrixParameterfr");
	cgGLSetStateMatrixParameter	= ( void(*)(CGparameter param, CGGLenum matrix,CGGLenum transform))	_GetRoutine(CgFramework,"cgGLSetStateMatrixParameter");
	cgGLSetParameter1f			= ( void(*)(CGparameter param, float x))							_GetRoutine(CgFramework,"cgGLSetParameter1f");
	cgGLGetParameter1f			= ( void(*)(CGparameter param, float *v))							_GetRoutine(CgFramework,"cgGLGetParameter1f");
	

	// to do or not to do ?
	//CFRelease(CgFramework);
	return Result;
}

