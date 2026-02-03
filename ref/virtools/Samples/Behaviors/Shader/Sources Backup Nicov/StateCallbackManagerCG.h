#ifndef StateCallbackManagerCG_H
#define StateCallbackManagerCG_H "$Id:$"

#include "XArray.h"
#include "XClassArray.h"
#include "CKRasterizer.h"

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



/*
//////////////////////////
// State caching system //
//////////////////////////
class StateCallbackManagerCG
{
public:
	////////////////////////
	// Singleton pattern  //
	////////////////////////
	static StateCallbackManagerCG &GetInstance()
	{
		static StateCallbackManagerCG stateManager;
		return stateManager;
	}

	//////////////////////////////////
	// State callbacks registration //
	//////////////////////////////////

	// Declare a state callback for a given cg state
	void DeclareStateCallback(const char *stateName, CGstatecallback setCallback, CGstatecallback resetCallback);	
	// Get the set callback associated with the given state
	CGstatecallback GetStateSetCallback(const char *stateName);
	// Get the reset callback associated with the given state
	CGstatecallback GetStateResetCallback(const char *stateName);
	// Register all state callbacks into a cg context
	void RegisterStateCallbacks(CGcontext context);
	// Register all state callbacks from a given cg context
	void UnregisterStateCallbacks(CGcontext context);

	//////////////////////
	// Context handling //
	//////////////////////

	// Get the render context associated with a CGcontext. This is necessary
	// since the state callback function doesn't provide a user value, and thus, we
	// only can retrieve the current CGcontext, at best...
	CKRenderContext* GetRenderContextFromCGContext(CGcontext context);
	// Add remove a render context and its associated cg context
	void RegisterRenderContext(CKRenderContext* rc, CGcontext cg);
	// Remove a render context
	void UnregisterRenderContext(CKRenderContext* rc);

	////////////////////////////////////
	// State setting helper functions //
	////////////////////////////////////

	// Get a context from a state assignement
	static CGcontext GetCGStateAssignementContext(CGstateassignment sa);

	// Set an render state from an actual render state assignement, through a CKRasterizerContext context
	// Setting a state through the CKRasterizerContext allows to 
	// (Various flavours)
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(CGstateassignment sa, VXRENDERSTATETYPE stateType);
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(CGstateassignment sa, VXRENDERSTATETYPE stateType);
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(CGstateassignment sa, VXRENDERSTATETYPE stateType);
	//
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(CGstateassignment sa, VXRENDERSTATETYPE stateType, bool defaultValue);
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(CGstateassignment sa, VXRENDERSTATETYPE stateType, int defaultValue);
	static void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(CGstateassignment sa, VXRENDERSTATETYPE stateType, float defaultValue);

private:
	struct CallbackInfo
	{
		XString				m_StateName;
		CGstatecallback		m_SetCallback;
		CGstatecallback		m_ResetCallback;
	};
	XClassArray<CallbackInfo> m_CallbackArray;
	struct ContextInfo
	{
		CKRenderContext* m_RenderContext;
		CGcontext		 m_CGContext;
	};
	XArray<ContextInfo> m_ContextArray; // linear search should be ok here, because we don't expect to have more than 1 context most of the time
	// mot of the time
	StateCallbackManagerCG() {} // private ctor for singleton pattern
};


/////////////
// Inlines //
/////////////

//-----------------------------------------------------------------------------
inline CGcontext StateCallbackManagerCG::GetCGStateAssignementContext(CGstateassignment sa)
{
	return cgGetEffectContext(cgGetTechniqueEffect(cgGetPassTechnique(cgGetStateAssignmentPass(sa))));
}


extern bool CGNoRenderState;

//-----------------------------------------------------------------------------
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(CGstateassignment sa, VXRENDERSTATETYPE stateType)
{	
	if (!CGNoRenderState) return;
	int nvalues;
	const CGbool *value = cgGetBoolStateAssignmentValues(sa, &nvalues);
	XASSERT(nvalues == 1);
	// get the associated context
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, *value ? 1 : 0);
}
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(CGstateassignment sa, VXRENDERSTATETYPE stateType, bool defaultValue)
{		
	if (!CGNoRenderState) return;
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, defaultValue);
}

//-----------------------------------------------------------------------------
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(CGstateassignment sa, VXRENDERSTATETYPE stateType)
{	
	if (!CGNoRenderState) return;
	int nvalues;
	const int *value = cgGetIntStateAssignmentValues(sa, &nvalues);
	XASSERT(nvalues == 1);
	// get the associated context
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, (CKDWORD) *value);
}
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(CGstateassignment sa, VXRENDERSTATETYPE stateType, int defaultValue)
{		
	if (!CGNoRenderState) return;
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, (CKDWORD) defaultValue);
}

//-----------------------------------------------------------------------------
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(CGstateassignment sa, VXRENDERSTATETYPE stateType)
{	
	if (!CGNoRenderState) return;
	int nvalues;
	const float *value = cgGetFloatStateAssignmentValues(sa, &nvalues);
	XASSERT(nvalues == 1);
	// get the associated context
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, (CKDWORD&) *value);
}
inline void StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(CGstateassignment sa, VXRENDERSTATETYPE stateType, float defaultValue)
{	
	if (!CGNoRenderState) return;
	CGcontext cgContext = GetCGStateAssignementContext(sa);
	CKRenderContext* rc = StateCallbackManagerCG::GetInstance().GetRenderContextFromCGContext(cgContext);
	rc->GetRasterizerContext()->SetRenderState(stateType, (CKDWORD&) defaultValue);
}


///////////////////////////////
// State registration macros //
///////////////////////////////

//-----------------------------------------------------------------------------
// Macro to register a callback associated with a state into the callback manager
#define REGISTER_GL_STATE_CALLBACK(StateName, SetCallback, ResetCallback) \
	static struct StateCallbackRegisterer_##StateName \
{ \
	StateCallbackRegisterer_##StateName() { StateCallbackManagerCG::GetInstance().DeclareStateCallback(#StateName, SetCallback, ResetCallback); } \
} StateCallbackRegisterer_Instance_##StateName;


//-----------------------------------------------------------------------------
// Handy macro to declare a state change callback and register it into the callback manager (boolean)
#define DECLARE_GL_STATE_CALLBACK_BOOL(StateName, RenderStateType, DefaultValue) \
	CGbool SetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(sa, RenderStateType); return CG_TRUE; } \
	CGbool ResetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementBool(sa, RenderStateType, DefaultValue); return CG_TRUE; } \
	REGISTER_GL_STATE_CALLBACK(StateName, SetCGStateCallback_##StateName, ResetCGStateCallback_##StateName);

//-----------------------------------------------------------------------------
// Handy macro to declare a state change callback and register it into the callback manager (int)
#define DECLARE_GL_STATE_CALLBACK_INT(StateName, RenderStateType, DefaultValue) \
	CGbool SetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(sa, RenderStateType); return CG_TRUE; } \
	CGbool ResetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementInt(sa, RenderStateType, DefaultValue); return CG_TRUE; } \
	REGISTER_GL_STATE_CALLBACK(StateName, SetCGStateCallback_##StateName, ResetCGStateCallback_##StateName);

//-----------------------------------------------------------------------------
// Handy macro to declare a state change callback and register it into the callback manager (float)
#define DECLARE_GL_STATE_CALLBACK_FLOAT(StateName, RenderStateType, DefaultValue) \
	CGbool SetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(sa, RenderStateType); return CG_TRUE; } \
	CGbool ResetCGStateCallback_##StateName(CGstateassignment sa) { StateCallbackManagerCG::SetRenderStateFromCGStateAssignementFloat(sa, RenderStateType, DefaultValue); return CG_TRUE; } \
	REGISTER_GL_STATE_CALLBACK(StateName, SetCGStateCallback_##StateName, ResetCGStateCallback_##StateName);


*/

#endif
