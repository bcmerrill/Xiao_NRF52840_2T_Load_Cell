#include "calibration_store.h"

#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>

using namespace Adafruit_LittleFS_Namespace;

#define CAL_FILENAME "/cal.bin"
#define CAL_MAGIC 0x48433731u  // "HC71"

struct CalData {
  uint32_t magic;
  int32_t offset;
  float scale;
};

static File calFile(InternalFS);
static bool fs_ready = false;

void calibrationBegin() {
  fs_ready = InternalFS.begin();
  if (!fs_ready) {
    Serial.println("Flash FS init failed");
  }
}

bool calibrationLoad(long &offset, float &scale) {
  if (!fs_ready) {
    return false;
  }

  if (!calFile.open(CAL_FILENAME, FILE_O_READ)) {
    return false;
  }

  CalData data;
  if (calFile.read((uint8_t *)&data, sizeof(data)) != (int)sizeof(data)) {
    calFile.close();
    return false;
  }
  calFile.close();

  if (data.magic != CAL_MAGIC) {
    return false;
  }

  offset = data.offset;
  scale = data.scale;
  return true;
}

bool calibrationSave(long offset, float scale) {
  if (!fs_ready) {
    return false;
  }

  InternalFS.remove(CAL_FILENAME);

  if (!calFile.open(CAL_FILENAME, FILE_O_WRITE)) {
    return false;
  }

  CalData data = {CAL_MAGIC, (int32_t)offset, scale};
  bool ok = calFile.write((uint8_t *)&data, sizeof(data)) == (int)sizeof(data);
  calFile.close();
  return ok;
}
