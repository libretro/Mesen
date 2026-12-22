#pragma once
#include "stdafx.h"
#include <assert.h>
#include <memory>
#include "BaseMapper.h"
#include "CPU.h"
#include "EmulationSettings.h"
#include "FdsLoader.h"
#include "Console.h"

class FdsAudio;

class FDS : public BaseMapper
{
private:
	static constexpr uint32_t NoDiskInserted = 0xFF;
	bool _disableAutoInsertDisk;

	std::unique_ptr<FdsAudio> _audio;
	EmulationSettings* _settings = nullptr;

	//Write registers
	uint16_t _irqReloadValue = 0;
	uint16_t _irqCounter = 0;
	bool _irqEnabled = false;
	bool _irqRepeatEnabled = false;

	bool _diskRegEnabled = true;
	bool _soundRegEnabled = true;

	uint8_t _writeDataReg = 0;
	
	bool _motorOn = false;
	bool _resetTransfer = false;
	bool _readMode = false;
	bool _crcControl = false;
	bool _diskReady = false;
	bool _diskIrqEnabled = false;

	int32_t _autoDiskEjectCounter = -1;
	int32_t _autoDiskSwitchCounter = -1;
	int32_t _restartAutoInsertCounter = -1;
	uint32_t _previousFrame = 0;
	int32_t _lastDiskCheckFrame = 0;
	int32_t _successiveChecks = 0;
	uint32_t _previousDiskNumber = FDS::NoDiskInserted;

	uint8_t _extConWriteReg = 0;

	//Read registers
	bool _badCrc = false;
	bool _endOfHead = false;
	bool _readWriteEnabled = false;

	uint8_t _readDataReg = 0;

	bool _diskWriteProtected = false;

	//Internal values
	uint32_t _diskNumber = FDS::NoDiskInserted;
	uint32_t _diskPosition = 0;
	uint32_t _delay = 0;	
	uint16_t _crcAccumulator;
	bool _previousCrcControlFlag = false;
	bool _gapEnded = true;
	bool _scanningDisk = false;
	bool _transferComplete = false;
	
	vector<uint8_t> _fdsRawData;
	vector<vector<uint8_t>> _fdsDiskSides;
	vector<vector<uint8_t>> _fdsDiskHeaders;
	string _romFilepath;

	vector<vector<uint8_t>> _orgDiskSides;
	vector<vector<uint8_t>> _orgDiskHeaders;

	bool _gameStarted = false;
	bool _needSave = false;
	bool _deferIpsLoad = false;
	bool _frontendOwnsIps = false;
	bool _allowNativeIpsWrite = true;
	bool _orgDiskComplete = true;
	vector<uint8_t> _saveBlob;

	void LoadLegacyIps();

protected:
	virtual uint16_t GetPRGPageSize() override { return 0x2000; }
	virtual uint16_t GetCHRPageSize() override { return 0x2000; }
	virtual uint32_t GetWorkRamPageSize() override { return 0x8000; }
	virtual uint32_t GetWorkRamSize() override { return 0x8000; }
	uint16_t RegisterStartAddress() override { return 0x4020; }
	uint16_t RegisterEndAddress() override { return 0x4092; }
	bool AllowRegisterRead() override { return true; }

	void InitMapper() override;
	void InitMapper(RomData &romData) override;
	vector<uint8_t> CreateIpsPatch();
	void Reset(bool softReset) override;

	uint32_t GetFdsDiskSideSize(uint8_t side);
	uint8_t ReadFdsDisk();
	void WriteFdsDisk(uint8_t value);

	void ProcessAutoDiskInsert();

	void ClockIrq();
	
	void ProcessCpuClock() override;
	void UpdateCrc(uint8_t value);

	void WriteRegister(uint16_t addr, uint8_t value) override;
	uint8_t ReadRegister(uint16_t addr) override;

	uint8_t ReadRAM(uint16_t addr) override;

	void StreamState(bool saving) override;

public:
	~FDS();

	void SaveBattery() override;
	void DeferIpsLoad() { _deferIpsLoad = true; }
	void SetIpsOwner(bool frontendOwnsIps, bool allowNativeIpsWrite);
	bool KeepsMountedDisk() const { return _frontendOwnsIps || !_allowNativeIpsWrite; }
	bool HasDiskBase(const vector<uint8_t>& rawData) const { return _fdsRawData == rawData; }
	void KeepMountedDisk(FDS& previous);
	size_t GetSaveBlobSize();
	size_t GetDiskStateSizeReserve() const;
	bool CopySaveBlob(void* data, size_t size);
	bool LoadSaveBlob(const void* data, size_t size);
	ConsoleFeatures GetAvailableFeatures() override;

	uint32_t GetSideCount();

	void EjectDisk();
	void InsertDisk(uint32_t diskNumber);
	uint32_t GetCurrentDisk();
	bool IsDiskInserted();

	bool IsAutoInsertDiskEnabled();
};
