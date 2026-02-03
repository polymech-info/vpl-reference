// Dx7SoundManager.cpp : Defines the entry point for the DLL application.
//

#ifndef Dx7SoundManager_H
//{secret}
#define Dx7SoundManager_H "$Id:$"

#include "CKSoundManager.h"

#pragma warning(disable:4786)


/*************************************************
Name: DX7SoundManager

Summary: Manages sounds.

TODO :manage the materials properties of sounds obstacles, for occlusion and reflections...
what's the best methos to choose and partitionnate the polygons to throw to the geom engine ????

Remarks:
	Sound management is done by the SoundManager which process
sounds to play and updates the listener (player ) position and settings.
	Sound management is done using DirectSound but can be disabled at 
startup by specify CK_CONFIG_DISABLEDSOUND in the initialization flags of CKInit.
	
The unique instance of this class may be retrieved through the global function CKGetSoundManager()

{Group:Managers classes}
See also: CKGetSoundManager,CKInit
*************************************************/
class DX7SoundManager : public DXSoundManager{
friend class CKWaveSound;
	////////////////////////////////////////////////////////
	//                Public Part                       ////
	////////////////////////////////////////////////////////
public :
	// Get the caps of the sound manager
	virtual CK_SOUNDMANAGER_CAPS GetCaps();

	// Creation
	virtual void* CreateSource(CK_WAVESOUND_TYPE flags,CKWaveFormat* wf,CKDWORD bytes,BOOL streamed);
	virtual void* DuplicateSource(void* source);
	virtual void  ReleaseSource(void* source);
	
	// Control
	virtual void Play(CKWaveSound*,void* source,CKBOOL loop);
	virtual void Pause(CKWaveSound*,void* source);
	virtual void SetPlayPosition(void* source,int pos);
	virtual int	 GetPlayPosition(void* source);
	virtual CKBOOL IsPlaying(void* source);

	// PCM Buffer Informations
	virtual CKERROR SetWaveFormat(void* source,CKWaveFormat& wf);
	virtual CKERROR GetWaveFormat(void* source,CKWaveFormat& wf);
	virtual int		GetWaveSize(void* source);

	
	// Buffer access
	virtual CKERROR Lock(void* source,CKDWORD dwWriteCursor,CKDWORD dwNumBytes,void **pvAudioPtr1,CKDWORD *dwAudioBytes1,void **pvAudioPtr2,CKDWORD *dwAudioBytes2,CK_WAVESOUND_LOCKMODE dwFlags);
	virtual CKERROR Unlock(void* source,void *pvAudioPtr1,CKDWORD dwNumBytes1,void *pvAudioPtr2,CKDWORD dwAudioBytes2);

	// 2D/3D Members Functions 
	virtual void SetType(void* source,CK_WAVESOUND_TYPE type);
	virtual CK_WAVESOUND_TYPE GetType(void* source);

	//----------------------------------------------------------
	// 2D/3D Settings
	void UpdateSettings(void* source,CK_SOUNDMANAGER_CAPS settingsoptions,CKWaveSoundSettings& settings,CKBOOL set = TRUE);
	
	//----------------------------------------------------------
	// 3D Settings
	void Update3DSettings(void* source,CK_SOUNDMANAGER_CAPS settingsoptions,CKWaveSound3DSettings& settings,CKBOOL set = TRUE);

	//-----------------------------------------------------
	// Listener settings
	virtual void UpdateListenerSettings(CK_SOUNDMANAGER_CAPS settingsoptions,CKListenerSettings& settings,CKBOOL set = TRUE);


// Initialization	
	virtual CKERROR OnCKInit();
	virtual CKERROR OnCKEnd();
	
// Pause Resume
	virtual CKERROR OnCKReset();
	
	virtual CKERROR PostClearAll();
	virtual CKERROR PostProcess();


	// Virtuals from Base Manager
	
	virtual CKBOOL	IsInitialized();

	////////////////////////////////////////////////////////
	////               Private Part                     ////
	////////////////////////////////////////////////////////	
	
	//{secret}	
	DX7SoundManager(CKContext *Context);
	//{secret}
	~DX7SoundManager();
	
protected :
	CKDWORD						ConvertCKTypeToDX7(void* source,CK_WAVESOUND_TYPE type);
	
	void InternalPause(void* source);
	void InternalPlay(void* source,CKBOOL loop = FALSE);

	// Top level Root Interface for A3D
	LPDIRECTSOUND				m_Root;
	// Primary Buffer
	LPDIRECTSOUNDBUFFER			m_Primary;
	// Interface to cotrol the listener parameters
	LPDIRECTSOUND3DLISTENER		m_Listener;

	// Blank back sound to avoid scratches
	LPDIRECTSOUNDBUFFER			m_BackSound;	

};

#endif

