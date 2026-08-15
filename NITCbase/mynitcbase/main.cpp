#include "Buffer/StaticBuffer.h"
#include "Cache/OpenRelTable.h"
#include <iostream>
#include <cstring>
#include "Disk_Class/Disk.h"
#include "define/constants.h"
#include "FrontendInterface/FrontendInterface.h"

int main(int argc, char *argv[]) {
  Disk disk_run;
  StaticBuffer buffer;
  OpenRelTable cache;

  return FrontendInterface::handleFrontend(argc, argv);
}
