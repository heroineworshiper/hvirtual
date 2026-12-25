#ifndef MIXERPOPUP_H
#define MIXERPOPUP_H



#include "guicast.h"
#include "mixer.inc"



class MixerMenuConfigure : public BC_MenuItem
{
public:
	MixerMenuConfigure(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};



class SelectCard : public BC_MenuItem
{
public:
    SelectCard(Mixer *mixer, int number);
    int handle_event();
    int number;
	Mixer *mixer;
};




class MixerMenuLockChannels : public BC_MenuItem
{
public:
	MixerMenuLockChannels(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};

class MixerMenuLockElements : public BC_MenuItem
{
public:
	MixerMenuLockElements(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};

class MixerMenuRead : public BC_MenuItem
{
public:
	MixerMenuRead(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};

class MixerMenuSave : public BC_MenuItem
{
public:
	MixerMenuSave(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};

class MixerMenuZero : public BC_MenuItem
{
public:
	MixerMenuZero(Mixer *mixer);
	int handle_event();
	Mixer *mixer;
};

class MixerMenu : public BC_PopupMenu
{
public:
	MixerMenu(Mixer *mixer);
	~MixerMenu();

	void create_objects();
    void update();
	
	Mixer *mixer;
	MixerMenuLockChannels *lock_channels;
	MixerMenuLockElements *lock_elements;
    ArrayList<SelectCard*> selectors;
};

#endif
