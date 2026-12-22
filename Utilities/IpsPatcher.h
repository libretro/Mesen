#pragma once

#include "stdafx.h"

class IpsPatcher
{
public:
	static bool PatchBuffer(string ipsFilepath, vector<uint8_t> &input, vector<uint8_t> &output);
	static bool PatchBuffer(vector<uint8_t>& ipsData, vector<uint8_t>& input, vector<uint8_t>& output);
	static bool PatchBuffer(std::istream &ipsFile, vector<uint8_t> &input, vector<uint8_t> &output);
	static bool PatchFixedBuffer(const void* ipsData, size_t size, vector<uint8_t>& image);
	static vector<uint8_t> CreatePatch(const vector<uint8_t>& originalData, const vector<uint8_t>& newData);
};