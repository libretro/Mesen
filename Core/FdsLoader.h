#pragma once
#include "stdafx.h"
#include <functional>
#include "BaseLoader.h"

struct RomData;

class FdsLoader : public BaseLoader
{
private:
	static constexpr size_t FdsDiskSideCapacity = 65500;

private:
	bool AddGaps(vector<uint8_t>& diskSide, const uint8_t* readBuffer);
	vector<uint8_t> LoadBios();

public:
	using BaseLoader::BaseLoader;

	//Set by a frontend that reads the BIOS through its own file system, such as the libretro VFS
	static std::function<bool(const string& path, vector<uint8_t>& data)> ReadBiosFile;

	vector<uint8_t> RebuildFdsFile(const vector<vector<uint8_t>>& diskData, bool needHeader);
	//False when a block does not fit, which ends its side,
	//or when a side lost the disk header it starts with in original
	bool LoadDiskData(const vector<uint8_t>& romFile, vector<vector<uint8_t>> &diskData,
		vector<vector<uint8_t>> &diskHeaders, const vector<uint8_t>* original = nullptr);
	void LoadRom(RomData& romData, vector<uint8_t>& romFile);
};