#ifndef OSCILLO_H
#define OSCILLO_H

class Oscillo
{
public:
	Oscillo  ( void );
	
	void Init( const float& initVal, const float& epsilon );
	
	bool Compute ( const float& src,
		 		   const float& deltaTime, 
                   const float& damping,
				   const float& frequency,
				   const float& magnitude );
    void SetEpsilon( const float& epsilon ) { m_epsilon = epsilon; }
					
	void Stabilise( const float& src );
					
	const bool&  IsStable( void ) const { return m_stable; }
	const float& GetValue( void ) const { return m_value;  }
	
private:
	bool  m_init;
	bool  m_stable;
	float m_value;
	
	float m_epsilon;
	
	float m_filter[3];	
};

 
extern int filtre3Rec( float x,
                       float X[3],
					   float K,
					   float u,
					   float v,
					   float epsilon );
					   
extern void filtre3NonRec( float x,
                           float X[3],
						   float K,
						   float u,
						   float v );
						   					 
extern void ComputeJelloFilterCoeffs( float frameFreq,
                                      float damping,
									  float oscillFreq,
									  float *K,
									  float *u,
									  float *v );
									  
extern void ComputeJelloFilterCoeffsT( float frameFreq,
                                       float damping,
									   float oscillfrequency,
									   float *K,
									   float *u,
									   float *v);
									   
extern int ComputeJelloFrom_mlk( float frameFreq,
                                 float m,
								 float lambda,
								 float k,
								 float *K,
								 float *u,
								 float *v );

#endif /* OSCILLO_H */
