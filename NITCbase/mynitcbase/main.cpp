#include "Buffer/StaticBuffer.h"
#include "Cache/OpenRelTable.h"
#include <iostream>
#include <cstring>
#include "Disk_Class/Disk.h"
#include "define/constants.h"
#include "FrontendInterface/FrontendInterface.h"

int main(int argc, char *argv[]) {
  Disk disk_run;

  RecBuffer relCatBuffer(RELCAT_BLOCK);
  HeadInfo relCatHeader;
  relCatBuffer.getHeader(&relCatHeader);

  bool updated = false;

  // walk the attribute catalog linked-list and update the schema entry
  int attrBlockNum = ATTRCAT_BLOCK;
  while (attrBlockNum != -1) {
    RecBuffer attrBuffer(attrBlockNum);
    HeadInfo attrHeader;
    attrBuffer.getHeader(&attrHeader);

    for (int slot = 0; slot < attrHeader.numEntries; slot++) {
      Attribute attrRecord[ATTRCAT_NO_ATTRS];
      attrBuffer.getRecord(attrRecord, slot);

      if (strcmp(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0 &&
          strcmp(attrRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, "Class") == 0) {
        strcpy(attrRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, "Batch");
        attrBuffer.setRecord(attrRecord, slot);
        updated = true;
      }
    }

    attrBlockNum = attrHeader.rblock;
  }

  if (updated) {
    std::cout << "Updated Student.Class -> Batch" << std::endl;
  } else {
    std::cout << "Student.Class was not found" << std::endl;
  }

  std::cout << "\nPrinting relation metadata again:\n";

  // print the relation catalog and all matching attribute-catalog entries again
  for (int i = 0; i < relCatHeader.numEntries; i++) {
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBuffer.getRecord(relCatRecord, i);

    printf("Relation: %s\n", relCatRecord[RELCAT_REL_NAME_INDEX].sVal);

    int currAttrBlock = ATTRCAT_BLOCK;
    while (currAttrBlock != -1) {
      RecBuffer currentAttrBuffer(currAttrBlock);
      HeadInfo currentAttrHeader;
      currentAttrBuffer.getHeader(&currentAttrHeader);

      for (int j = 0; j < currentAttrHeader.numEntries; j++) {
        Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        currentAttrBuffer.getRecord(attrCatRecord, j);

        if (strcmp(attrCatRecord[ATTRCAT_REL_NAME_INDEX].sVal,
                   relCatRecord[RELCAT_REL_NAME_INDEX].sVal) == 0) {
          const char *attrType =
              attrCatRecord[ATTRCAT_ATTR_TYPE_INDEX].nVal == NUMBER ? "NUM" : "STR";
          printf("  %s: %s\n", attrCatRecord[ATTRCAT_ATTR_NAME_INDEX].sVal,
                 attrType);
        }
      }

      currAttrBlock = currentAttrHeader.rblock;
    }

    printf("\n");
  }

  return 0;
}