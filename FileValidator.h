#pragma once
#include <string>
#include <istream>
#include <fstream>
#include <cstdint>

class FileValidator {
private:
    static std::string trimCR(std::string s) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        return s;
    }

public:
    static bool validateSignature(std::istream& in) {
        std::string sig;
        std::getline(in, sig);
        return trimCR(sig) == "SHOP_SAVE_V1";
    }

    static bool validateVersion(std::istream& in) {
        std::string ver;
        std::getline(in, ver);
        return trimCR(ver) == "1";
    }

    static unsigned int crc32(const std::string& data) {
        uint32_t crc = 0xFFFFFFFF;
        for (unsigned char c : data) {
            crc ^= c;
            for (int k = 0; k < 8; k++) {
                crc = (crc >> 1) ^ (0xEDB88320 & (-(crc & 1)));
            }
        }
        return ~crc;
    }

    static uint32_t calculateCRC32(const std::string& data) {
        return crc32(data);
    }

    static bool validateCRC32(const std::string& json, uint32_t expectedCRC) {
        return crc32(json) == expectedCRC;
    }

    static bool validate(std::istream& in, std::string& outJson) {
        if (!validateSignature(in)) return false;
        if (!validateVersion(in)) return false;

        std::string crcLine;
        std::getline(in, crcLine);
        crcLine = trimCR(crcLine);
        uint32_t expectedCRC = 0;
        try {
            expectedCRC = static_cast<uint32_t>(std::stoul(crcLine, nullptr, 10));
        } catch (...) {
            return false;
        }

        std::string jsonContent((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (!validateCRC32(jsonContent, expectedCRC)) return false;

        outJson = jsonContent;
        return true;
    }

    static bool validate(const std::string& filename) {
        std::ifstream in(filename);
        if (!in.is_open()) return false;
        std::string dummy;
        return validate(in, dummy);
    }
};
