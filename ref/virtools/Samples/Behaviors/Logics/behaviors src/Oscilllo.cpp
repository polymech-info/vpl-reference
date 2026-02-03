/***************************************************************************
*
* Attention, cette librairie (comme les autres ...) est la stricte propriete
* intellectuelle de Z-A/David Nahon
*
* L'utilistation de celle-ci sans l'autorisation de ses ayants droits
* est passible de poursuites judiciaires pouvant entreiner des peines lourdes.
*
* A bon entendeur salut.
*
* david@z-a.net
*
*
* based on /usrmilou/people/david/UTILS/INC/RCS/utils.h,v
*
* (c) Copyright 1997-1999, Z.A Production/David Nahon.
*
* Historique des revisions: $Log: utils.h,v $
* Revision 1.1  1999/08/12  22:39:25  david
* Initial revision
*
* Revision 12.0  1998/05/20  09:07:02  david
*
*/

#include "precomp.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "Oscillo.h"

CKERROR OscilloCallBack( const CKBehaviorContext& bContext );

 /*
  * calcule les coefs du filtre en fct de 
  *	<frequency> : frequency = 1/T
  *	<facteur Amort> : damping
  *     <OscilperSec>	: oscilpersec
  *  met a jours la ligne d'info
  */
 void ComputeJelloFilterCoeffsT( float T,
								 float damping, 
								 float oscillFreq,
								 float* K,
								 float* u,
								 float* v )
 {
    float omega0;
    float alpha;
    float beta;
    float d;

	omega0 = (float) (  2.0 * M_PI * (double)oscillFreq  );

    /* amort = damping / sqrt( damping*damping + omega0*omega0 ); */
    
#if 0
    alpha=2 * damping/ ( damping*damping + omega0*omega0);
    beta = 1 / ( damping*damping + omega0*omega0);
#else
    /* optimisation */
    beta = 1 / ( damping*damping + omega0*omega0);
    alpha=2*damping*beta;
#endif
    d=T*(T+alpha)+beta;
    
    *K=T*T/d;
    *v=-1* beta/d;
    *u=1-*v-*K;	
 }

void ComputeJelloFilterCoeffs( float  frameFreq,
                               float  damping,  
                               float  oscillFreq,
							   float* K,
							   float* u,
							   float* v )
{
    ComputeJelloFilterCoeffsT( 1/frameFreq, damping, oscillFreq, K, u, v );
}
 
 /*
  * calcule les coefs du filtre en fct de 
  *	frequency :		: frequency
  *	m			: masse de l'objet
  *	coef de l'amortisseur   : lambda
  *     coef du ressort 	: k
  *  retourne faux si pas stable ( il faut 4*m*k-lambda*lambda >= 0)
  */
 int ComputeJelloFrom_mlk( float frameFreq,
                           float m,
						   float lambda,
						   float k,
						   float* K,
						   float* u,
						   float* v )
 {
    float damping = lambda / (2*m);
    float omega02 = (k/m - damping*damping);
    
    if (omega02 <0) 
	{
		//printf("filtre instable\n");
		return 0;
	}
    
    //printf("amort :%f, oscillpersec :%f\n", damping, sqrt(omega02)/(2*M_PI));  	
    
    ComputeJelloFilterCoeffs( frameFreq, damping, (float)sqrt(omega02)/(2*M_PI), K, u, v);
    return 1; 
 }

/* 
 * recoit a et met dans A[0] la valeur filtree
 * A[1] et A[2] sont les valeurs filtrees aux intants n-1 et n-2
 * retourne 1 si equilibre, 0 si non
 */
int filtre3Rec( float a, float* A, float K, float u, float v, float epsilon ) 
{
    A[0] = K*a + u*A[1] + v*A[2];
           
    if (fabs( (a-A[0]) )< epsilon) {
	    A[0]=a;
        return 1;
    }    
       
    A[2] = A[1];
    A[1] = A[0];
    
    return 0;
}

Oscillo::Oscillo( void ) :
	m_init  ( false ),	
	m_value ( 0 ),
	m_stable( false )	
{
}

void
Oscillo::Init( const float& value, const float& epsilon )
{
	m_filter[0]  =  m_filter[1] = m_filter[2] = value;    
	m_init    = true;
	m_stable  = true;
	m_epsilon = epsilon;
}

bool
Oscillo::Compute( const float& src,
				  const float& deltaTime, 
                  const float& damping,
				  const float& oscillFreq,
				  const float& magnitude )				  
{
	float K, u,v;
    
    if( !m_init ) 
    {
        return false;
    }
	
    ComputeJelloFilterCoeffsT( deltaTime, damping, oscillFreq, &K, &u, &v );
	
    m_stable = filtre3Rec( src, &(m_filter[0]),  K,  u,  v, m_epsilon) ; 
    float rel = m_filter[0] - src;
	
    rel *= magnitude;
    
    m_value = src + rel;
        
    return true;
}

void
Oscillo::Stabilise( const float& src )
{
	m_filter[0] = m_filter[1] = m_filter[2] = src;
}


/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Oscillo
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////


CKObjectDeclaration	*FillBehaviorOscilloDecl();
CKERROR CreateOscilloProto(CKBehaviorPrototype **);
int OscilloFct(const CKBehaviorContext& behcontext);


CKObjectDeclaration	*FillBehaviorOscilloDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("David's Magic Filter");	
    od->SetDescription("David's Magic Filter.");
    od->SetType( CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x42ed6773,0x45f03640));
    od->SetAuthorGuid(VIRTOOLS_GUID);
    od->SetAuthorName("David Nahon");    
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateOscilloProto);
    od->SetCompatibleClassId(CKCID_BEOBJECT);    
    od->SetCategory("VR/Devices");
    return od;
}


CKERROR CreateOscilloProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("David's Magic Filter");
    if(!proto) return CKERR_OUTOFMEMORY;

    proto->DeclareInput("Init");
    proto->DeclareInput("Stabilise");
    proto->DeclareInput("Loop In");
    
    proto->DeclareOutput("Init Ok");
    proto->DeclareOutput("Stabilised");
    proto->DeclareOutput("Loop Out");

    proto->DeclareInParameter( "Init Value", CKPGUID_FLOAT, "0" );
    proto->DeclareInParameter( "Target"    , CKPGUID_FLOAT, "0" );

    VxVector magnitudeSlider( 1.0f, 0.1f, 10.0f);
    proto->DeclareInParameter( "Magnitude" , CKPGUID_FLOATSLIDER, &magnitudeSlider, sizeof( magnitudeSlider ) );

    VxVector dampingSlider( 0.5f, 0.1f, 10.0f );
    proto->DeclareInParameter( "Damping"   , CKPGUID_FLOATSLIDER, &dampingSlider, sizeof( dampingSlider ) );

    VxVector frequencySlider( 2.0f, 0.1f, 10.0f);
    proto->DeclareInParameter( "Frequency" , CKPGUID_FLOATSLIDER, &frequencySlider, sizeof( frequencySlider ) );
    
    proto->DeclareInParameter( "Stabilization Threshold", CKPGUID_FLOAT,"0.001" );
    proto->DeclareOutParameter( "Value", CKPGUID_FLOAT );

    proto->DeclareLocalParameter(NULL, CKPGUID_POINTER);
    
    proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)CKBEHAVIOR_INTERNALLYCREATEDLOCALPARAMS);
    proto->SetFunction(OscilloFct);
    // CallBack Function
    proto->SetBehaviorCallbackFct( OscilloCallBack, CKCB_BEHAVIORATTACH|CKCB_BEHAVIORDETACH|CKCB_BEHAVIORLOAD );

    *pproto = proto;
    return CK_OK;

}

int OscilloFct(const CKBehaviorContext& behcontext)
{
    CKBehavior* beh = behcontext.Behavior;

    Oscillo* oscillo = 0;    
       
    beh->GetLocalParameterValue(0, &oscillo );

    if( oscillo == 0 )
    {
        return CKBR_BEHAVIORERROR;
    }

    float initValue, target, epsilon; 
    VxVector magnitude, damping, frequency;
    
    beh->GetInputParameterValue( 0, &initValue );
    beh->GetInputParameterValue( 1, &target );
    beh->GetInputParameterValue( 2, &magnitude );
    beh->GetInputParameterValue( 3, &damping );
    beh->GetInputParameterValue( 4, &frequency );
    beh->GetInputParameterValue( 5, &epsilon );
    
    float dt = beh->GetCKContext()->GetTimeManager()->GetLastDeltaTime() / 1000.0f;

    if( beh->IsInputActive(0) )
    {
        beh->ActivateInput(0,FALSE);
        
        oscillo->Init( initValue, epsilon );
        oscillo->Compute( target, dt, damping[0], frequency[0], magnitude[0] );

        beh->ActivateOutput(0);
    }
    
    if( beh->IsInputActive( 1 ) )
    {
        beh->ActivateInput(1,FALSE);
        
        oscillo->Stabilise( target );
    }

    if( beh->IsInputActive(2))
    {
        beh->ActivateInput(2, FALSE);
      
        oscillo->SetEpsilon( epsilon );
        oscillo->Compute( target, dt, damping[0], frequency[0], magnitude[0] );
    }

    float value = oscillo->GetValue();
    beh->SetOutputParameterValue(0,&value);
    
    beh->ActivateOutput(2);
    
    if( oscillo->IsStable() )
    {
        beh->ActivateOutput( 1 );
    }

    return CKBR_OK;
}

CKERROR OscilloCallBack( const CKBehaviorContext& bContext )
{
    CKBehavior* beh = bContext.Behavior;

    switch( bContext.CallbackMessage ){

    case CKM_BEHAVIORLOAD:
    case CKM_BEHAVIORATTACH:
        {
            Oscillo* oscillo = new Oscillo;
           
            beh->SetLocalParameterValue(0, &oscillo, sizeof( oscillo ) );
        }
        break;

    case CKM_BEHAVIORDETACH:
        {            
            Oscillo* oscillo;
            beh->GetLocalParameterValue( 0, &oscillo );
            
            if( oscillo != 0 )
            {
                delete oscillo;
            }            
        }
        break;

    default:
        break;
    }

    return CKBR_OK;
}
