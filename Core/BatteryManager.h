#pragma once
#include "stdafx.h"
#include <memory>

class IBatteryProvider
{
public:
	virtual vector<uint8_t> LoadBattery(string extension) = 0;
};

class IBatteryRecorder
{
public:
	virtual void OnLoadBattery(string extension, vector<uint8_t> batteryData) = 0;
};

class BatteryManager
{
private:
	string _romName;
	bool _saveEnabled;
	bool _persistenceEnabled = true;
	string GetBasePath();

	std::weak_ptr<IBatteryProvider> _provider;
	std::weak_ptr<IBatteryRecorder> _recorder;

public:
	void Initialize(string romName);

	void SetSaveEnabled(bool enabled);
	void SetPersistenceEnabled(bool enabled) { _persistenceEnabled = enabled; }
	
	void SetBatteryProvider(std::shared_ptr<IBatteryProvider> provider);
	void SetBatteryRecorder(std::shared_ptr<IBatteryRecorder> recorder);
	
	string GetBatteryName(const string& extension);
	void SaveBattery(string extension, uint8_t* data, uint32_t length);
	
	vector<uint8_t> LoadBattery(string extension);
	void LoadBattery(string extension, uint8_t* data, uint32_t length);
};
