#include "Buffer/StaticBuffer.h"
#include "Cache/OpenRelTable.h"
#include <iostream>
#include <cstring>
#include "Disk_Class/Disk.h"
#include "define/constants.h"
#include "FrontendInterface/FrontendInterface.h"

int main(int argc, char *argv[]) {
  // Initialize Disk
  Disk disk_run;
  
  // Initialize StaticBuffer (loads block allocation map)
  StaticBuffer buffer;
  
  // Initialize OpenRelTable (loads catalogs into cache)
  OpenRelTable relTable;
  
  // Get and print relation catalog entry for RELATIONCAT
  RelCatEntry relCatEntry;
  RelCacheTable::getRelCatEntry(RELCAT_RELID, &relCatEntry);
  
  std::cout << "Relation: " << relCatEntry.relName << "\n";
  std::cout << "  RelName: STR\n";
  std::cout << "  #Attributes: NUM\n";
  std::cout << "  #Records: NUM\n";
  std::cout << "  FirstBlock: NUM\n";
  std::cout << "  LastBlock: NUM\n";
  std::cout << "  #Slots: NUM\n";
  
  // Get and print relation catalog entry for ATTRIBUTECAT
  RelCatEntry attrCatEntry;
  RelCacheTable::getRelCatEntry(ATTRCAT_RELID, &attrCatEntry);
  
  std::cout << "\nRelation: " << attrCatEntry.relName << "\n";
  std::cout << "  AttributeName: STR\n";
  std::cout << "  AttributeType: NUM\n";
  std::cout << "  PrimaryFlag: NUM\n";
  std::cout << "  RootBlock: NUM\n";
  std::cout << "  Offset: NUM\n";

  return 0;
}
