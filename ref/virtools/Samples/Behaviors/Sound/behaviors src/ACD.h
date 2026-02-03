////
//
//
//  ACD : CD Wrapper
//
//
////

class ACD
{
  // Construction / Destructor
  public:
    ACD();
	  virtual ~ACD();

  // Attributes
  public:
    unsigned int wDeviceID;
    int m_state;
    int first_track;
    int end_track;
    int start_time;
    int end_time;

  // Operations
  public:
    BOOL OpenDevice( char *name="cdaudio" );
    BOOL Play();
    BOOL Stop();
    BOOL Pause();
    BOOL CloseDevice();
    int GetTrackCount();
};
