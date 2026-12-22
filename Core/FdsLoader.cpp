#include "stdafx.h"
#include "FdsLoader.h"
#include <algorithm>
#include "../Utilities/FolderUtilities.h"
#include "../Utilities/CRC32.h"
#include "RomData.h"
#include "MapperFactory.h"
#include "GameDatabase.h"
#include "EmulationSettings.h"

bool FdsLoader::AddGaps(vector<uint8_t>& diskSide, const uint8_t* readBuffer)
{
	//Start image with 28300 bits of gap
	diskSide.insert(diskSide.end(), 28300 / 8, 0);

	for(size_t j = 0; j < FdsDiskSideCapacity;) {
		uint8_t blockType = readBuffer[j];
		uint32_t blockLength = 1;
		switch(blockType) {
			case 1: blockLength = 56; break; //Disk header
			case 2: blockLength = 2; break; //File count
			case 3: blockLength = 16; break; //File header
			case 4:
				if(j < 3)
					return false;
				blockLength = 1 + readBuffer[j - 3] + readBuffer[j - 2] * 0x100;
				break;
			default: return true; //End parsing when we encounter an invalid block type (This is what Nestopia apppears to do)
		}

		if(blockLength > FdsDiskSideCapacity - j)
			return false;

		if(blockType == 0) {
			diskSide.push_back(blockType);
		} else {
			diskSide.push_back(0x80);
			diskSide.insert(diskSide.end(), &readBuffer[j], &readBuffer[j] + blockLength);

			//Fake CRC value
			diskSide.push_back(0x4D);
			diskSide.push_back(0x62);

			//Insert 976 bits of gap after a block
			diskSide.insert(diskSide.end(), 976 / 8, 0);
		}

		j += blockLength;
	}
	return true;
}

std::function<bool(const string&, vector<uint8_t>&)> FdsLoader::ReadBiosFile;

vector<uint8_t> FdsLoader::LoadBios()
{
	//For FDS, the PRG ROM is the FDS BIOS (8k)
	vector<uint8_t> biosData;

	if(ReadBiosFile) {
		//The frontend's system folder can end with either separator
		string folder = FolderUtilities::GetHomeFolder();
		if(!folder.empty() && folder.back() != '/' && folder.back() != '\\') {
			folder += '/';
		}
		for(const char* name : { "FdsBios.bin", "disksys.rom" }) {
			if(ReadBiosFile(folder + name, biosData)) {
				return biosData;
			}
		}
		return {};
	}

	ifstream biosFile(FolderUtilities::CombinePath(FolderUtilities::GetHomeFolder(), "FdsBios.bin"), ios::in | ios::binary);
	if(biosFile) {
		return vector<uint8_t>(std::istreambuf_iterator<char>(biosFile), {});
	} else {
		biosFile.open(FolderUtilities::CombinePath(FolderUtilities::GetHomeFolder(), "disksys.rom"), ios::in | ios::binary);
		if(biosFile) {
			return vector<uint8_t>(std::istreambuf_iterator<char>(biosFile), {});
		}
	}
	return {};
}

vector<uint8_t> FdsLoader::RebuildFdsFile(const vector<vector<uint8_t>>& diskData, bool needHeader)
{
	vector<uint8_t> output;
	output.reserve(diskData.size() * FdsDiskSideCapacity + 16);

	if(needHeader) {
		uint8_t header[16] = { 'F', 'D', 'S', '\x1a', (uint8_t)diskData.size(), '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0' };
		output.insert(output.end(), header, header + sizeof(header));
	}

	for(const vector<uint8_t>& diskSide : diskData) {
		bool inGap = true;
		size_t i = 0, len = diskSide.size();
		size_t sideStart = output.size();
		size_t gapNeeded = FdsDiskSideCapacity;
		while(i < len) {
			if(inGap) {
				if(diskSide[i] == 0x80) {
					inGap = false;
				}
				i++;
			} else {
				uint32_t blockLength = 1;
				switch(diskSide[i]) {
					case 1: blockLength = 56; break; //Disk header
					case 2: blockLength = 2; break; //File count
					case 3: blockLength = 16; break; //File header
					case 4:
						//Same rule as AddGaps, so a side it loaded rebuilds to the same bytes
						if(output.size() - sideStart < 3)
							blockLength = 0;
						else
							blockLength = 1 + output[output.size() - 3] + output[output.size() - 2] * 0x100;
						break;
				}
				if(!blockLength || blockLength > len - i || blockLength > gapNeeded)
					break;
				output.insert(output.end(), &diskSide[i], &diskSide[i] + blockLength);
				gapNeeded -= blockLength;
				i += blockLength;
				i += 2; //Skip CRC after block

				inGap = true;
			}
		}
		output.insert(output.end(), gapNeeded, 0);
	}

	return output;
}

bool FdsLoader::LoadDiskData(const vector<uint8_t>& romFile, vector<vector<uint8_t>>& diskData,
	vector<vector<uint8_t>>& diskHeaders, const vector<uint8_t>* original)
{
	uint8_t numberOfSides = 0;
	size_t fileOffset = 0;
	bool hasHeader = romFile.size() >= 4 && memcmp(romFile.data(), "FDS\x1a", 4) == 0;
	if(hasHeader) {
		if(romFile.size() < 16)
			return false;
		numberOfSides = romFile[4];
		fileOffset = 16;
	} else {
		numberOfSides = (uint8_t)(romFile.size() / 65500);
	}

	//Some dumps declare more sides than they hold
	size_t sidesPresent = (romFile.size() - fileOffset) / FdsDiskSideCapacity;
	if(numberOfSides > sidesPresent)
		numberOfSides = (uint8_t)sidesPresent;
	if(!numberOfSides)
		return false;

	bool complete = true;
	for(uint32_t i = 0; i < numberOfSides; i++) {
		if(original && fileOffset < original->size() && (*original)[fileOffset] == 1 && romFile[fileOffset] != 1)
			return false;
		diskData.push_back(vector<uint8_t>());
		vector<uint8_t> &fdsDiskImage = diskData.back();

		diskHeaders.push_back(vector<uint8_t>(romFile.data() + fileOffset + 1, romFile.data() + fileOffset + 57));

		//A block that does not fit ends its side
		if(!AddGaps(fdsDiskImage, &romFile[fileOffset]))
			complete = false;
		fileOffset += FdsDiskSideCapacity;

		//Ensure the image is 65500 bytes
		if(fdsDiskImage.size() < FdsDiskSideCapacity) {
			fdsDiskImage.resize(FdsDiskSideCapacity);
		}
	}
	return complete;
}

void FdsLoader::LoadRom(RomData& romData, vector<uint8_t>& romFile)
{
	romData.Info.Hash.PrgCrc32 = CRC32::GetCRC(romFile.data(), romFile.size());

	romData.Info.Format = RomFormat::Fds;
	romData.Info.MapperID = MapperFactory::FdsMapperID;
	romData.Info.Mirroring = MirroringType::Vertical;
	romData.PrgRom = LoadBios();
	romData.Info.System = GameSystem::FDS;

	if(romData.PrgRom.size() != 0x2000) {
		romData.Error = true;
		romData.BiosMissing = true;
	}
}
