#include "BlockAccess.h"

#include <cstring>

int BlockAccess::insert(int relId, union Attribute *record) {
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  RelCatEntry relCatEntry;
  int ret = RelCacheTable::getRelCatEntry(relId, &relCatEntry);
  if (ret != SUCCESS) {
    return ret;
  }

  int numAttrs = relCatEntry.numAttrs;
  int numSlots = relCatEntry.numSlotsPerBlk;
  int currentBlock = relCatEntry.firstBlk;

  while (currentBlock != -1) {
    RecBuffer recBuffer(currentBlock);
    HeadInfo head;
    ret = recBuffer.getHeader(&head);
    if (ret != SUCCESS) {
      return ret;
    }

    unsigned char *slotMap = new unsigned char[head.numSlots];
    ret = recBuffer.getSlotMap(slotMap);
    if (ret != SUCCESS) {
      delete[] slotMap;
      return ret;
    }

    for (int slot = 0; slot < head.numSlots; slot++) {
      if (slotMap[slot] == SLOT_UNOCCUPIED) {
        slotMap[slot] = SLOT_OCCUPIED;
        ret = recBuffer.setSlotMap(slotMap);
        if (ret != SUCCESS) {
          delete[] slotMap;
          return ret;
        }

        ret = recBuffer.setRecord(record, slot);
        if (ret != SUCCESS) {
          delete[] slotMap;
          return ret;
        }

        head.numEntries++;
        ret = recBuffer.setHeader(&head);
        if (ret != SUCCESS) {
          delete[] slotMap;
          return ret;
        }

        relCatEntry.numRecs++;
        relCatEntry.lastBlk = currentBlock;
        ret = RelCacheTable::setRelCatEntry(relId, &relCatEntry);
        delete[] slotMap;
        return ret;
      }
    }

    delete[] slotMap;
    currentBlock = head.rblock;
  }

  int prevBlock = relCatEntry.lastBlk;
  RecBuffer newBlock;
  int newBlockNum = newBlock.getBlockNum();

  if (newBlockNum < 0) {
    return E_DISKFULL;
  }

  HeadInfo newHeader;
  memset(&newHeader, 0, sizeof(newHeader));
  newHeader.blockType = REC;
  newHeader.pblock = -1;
  newHeader.lblock = prevBlock;
  newHeader.rblock = -1;
  newHeader.numEntries = 1;
  newHeader.numAttrs = numAttrs;
  newHeader.numSlots = numSlots;

  RecBuffer recNew(newBlockNum);
  ret = recNew.setHeader(&newHeader);
  if (ret != SUCCESS) {
    return ret;
  }

  unsigned char *newSlotMap = new unsigned char[numSlots];
  memset(newSlotMap, SLOT_UNOCCUPIED, numSlots);
  newSlotMap[0] = SLOT_OCCUPIED;
  ret = recNew.setSlotMap(newSlotMap);
  delete[] newSlotMap;
  if (ret != SUCCESS) {
    return ret;
  }

  ret = recNew.setRecord(record, 0);
  if (ret != SUCCESS) {
    return ret;
  }

  if (prevBlock != -1) {
    RecBuffer prevRec(prevBlock);
    HeadInfo prevHead;
    ret = prevRec.getHeader(&prevHead);
    if (ret != SUCCESS) {
      return ret;
    }
    prevHead.rblock = newBlockNum;
    ret = prevRec.setHeader(&prevHead);
    if (ret != SUCCESS) {
      return ret;
    }
  } else {
    relCatEntry.firstBlk = newBlockNum;
  }

  relCatEntry.lastBlk = newBlockNum;
  relCatEntry.numRecs++;
  return RelCacheTable::setRelCatEntry(relId, &relCatEntry);
}

RecId BlockAccess::linearSearch(int relId, char attrName[ATTR_SIZE], union Attribute attrVal, int op) {
    RecId prevRecId = {-1, -1};
    int index = RelCacheTable::getSearchIndex(relId, &prevRecId);
    if (index != SUCCESS) {
        return RecId{-1, -1};
    }
    RelCatEntry relCatEntry;
    int block,slot;
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        int ret = RelCacheTable::getRelCatEntry(relId, &relCatEntry);
        if (ret != SUCCESS) {
            return RecId{-1, -1};
        }
        block = relCatEntry.firstBlk;
        slot = 0;
    }
    else
    {
        block = prevRecId.block;
        slot = prevRecId.slot + 1;
    }

    while (block != -1)
    {
        RecBuffer recBuffer(block);
        HeadInfo head;
        int ret = recBuffer.getHeader(&head);
        if (ret != SUCCESS) {
            return RecId{-1, -1};
        }
        if (head.numSlots <= 0 || head.numSlots > BLOCK_SIZE) {
            return RecId{-1, -1};
        }
        unsigned char *slotMap = new unsigned char[head.numSlots];
        ret = recBuffer.getSlotMap(slotMap);
        if (ret != SUCCESS) {
            delete[] slotMap;
            return RecId{-1, -1};
        }

        if(slot >= head.numSlots)
        {
            delete[] slotMap;
            slot = 0;
            block = head.rblock;
            continue;
        }

        if(slotMap[slot] == SLOT_UNOCCUPIED)
        {
            delete[] slotMap;
            slot++;
            continue;
        }

        Attribute record[125];
        ret = recBuffer.getRecord(record, slot);
        if (ret != SUCCESS) {
            delete[] slotMap;
            return RecId{-1, -1};
        }

        AttrCatEntry attrCatEntry;
        ret = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry);
        if (ret != SUCCESS) {
            delete[] slotMap;
            return RecId{-1, -1};
        }

        int cmpVal;
        cmpVal = compareAttrs(record[attrCatEntry.offset], attrVal, attrCatEntry.attrType);
        if (
            (op == NE && cmpVal != 0) ||
            (op == LT && cmpVal < 0) ||
            (op == LE && cmpVal <= 0) ||
            (op == EQ && cmpVal == 0) ||
            (op == GT && cmpVal > 0) ||
            (op == GE && cmpVal >= 0)
        ) {
            RecId matchingRecordId = {block, slot};
            ret = RelCacheTable::setSearchIndex(relId, &matchingRecordId);
            delete[] slotMap;
            if (ret != SUCCESS) {
                return RecId{-1, -1};
            }

            return matchingRecordId;
        }

        delete[] slotMap;

        slot++;
    }

    RecId invalidRecId = {-1, -1};
    RelCacheTable::setSearchIndex(relId, &invalidRecId);
    return invalidRecId;
}

int BlockAccess::renameRelation(char *oldName, char *newName) {
  RecBuffer relCatBuffer(RELCAT_BLOCK);
  HeadInfo relCatHeader;
  int ret = relCatBuffer.getHeader(&relCatHeader);
  if (ret != SUCCESS) {
    return ret;
  }

  int foundOld = -1;
  int foundNew = -1;
  for (int slot = 0; slot < relCatHeader.numEntries; slot++) {
    union Attribute record[RELCAT_NO_ATTRS];
    ret = relCatBuffer.getRecord(record, slot);
    if (ret != SUCCESS) {
      return ret;
    }

    if (strcmp(record[RELCAT_REL_NAME_INDEX].sVal, oldName) == 0) {
      foundOld = slot;
    }
    if (strcmp(record[RELCAT_REL_NAME_INDEX].sVal, newName) == 0) {
      foundNew = slot;
    }
  }

  if (foundOld == -1) {
    return E_RELNOTEXIST;
  }
  if (foundNew != -1) {
    return E_RELEXIST;
  }

  union Attribute record[RELCAT_NO_ATTRS];
  ret = relCatBuffer.getRecord(record, foundOld);
  if (ret != SUCCESS) {
    return ret;
  }

  strcpy(record[RELCAT_REL_NAME_INDEX].sVal, newName);
  ret = relCatBuffer.setRecord(record, foundOld);
  if (ret != SUCCESS) {
    return ret;
  }

  int attrBlockNum = ATTRCAT_BLOCK;
  while (attrBlockNum != -1) {
    RecBuffer attrBuffer(attrBlockNum);
    HeadInfo attrHeader;
    ret = attrBuffer.getHeader(&attrHeader);
    if (ret != SUCCESS) {
      return ret;
    }

    for (int slot = 0; slot < attrHeader.numEntries; slot++) {
      union Attribute attrRecord[ATTRCAT_NO_ATTRS];
      ret = attrBuffer.getRecord(attrRecord, slot);
      if (ret != SUCCESS) {
        return ret;
      }

      if (strcmp(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, oldName) == 0) {
        strcpy(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, newName);
        ret = attrBuffer.setRecord(attrRecord, slot);
        if (ret != SUCCESS) {
          return ret;
        }
      }
    }

    attrBlockNum = attrHeader.rblock;
  }

  return SUCCESS;
}

int BlockAccess::renameAttribute(char *relName, char *oldName, char *newName) {
  RecBuffer relCatBuffer(RELCAT_BLOCK);
  HeadInfo relCatHeader;
  int ret = relCatBuffer.getHeader(&relCatHeader);
  if (ret != SUCCESS) {
    return ret;
  }

  bool relationExists = false;
  for (int slot = 0; slot < relCatHeader.numEntries; slot++) {
    union Attribute record[RELCAT_NO_ATTRS];
    ret = relCatBuffer.getRecord(record, slot);
    if (ret != SUCCESS) {
      return ret;
    }
    if (strcmp(record[RELCAT_REL_NAME_INDEX].sVal, relName) == 0) {
      relationExists = true;
      break;
    }
  }

  if (!relationExists) {
    return E_RELNOTEXIST;
  }

  int attrBlockNum = ATTRCAT_BLOCK;
  while (attrBlockNum != -1) {
    RecBuffer attrBuffer(attrBlockNum);
    HeadInfo attrHeader;
    ret = attrBuffer.getHeader(&attrHeader);
    if (ret != SUCCESS) {
      return ret;
    }

    for (int slot = 0; slot < attrHeader.numEntries; slot++) {
      union Attribute record[ATTRCAT_NO_ATTRS];
      ret = attrBuffer.getRecord(record, slot);
      if (ret != SUCCESS) {
        return ret;
      }

      if (strcmp(record[ATTRCAT_REL_NAME_INDEX].sVal, relName) == 0 &&
          strcmp(record[ATTRCAT_ATTR_NAME_INDEX].sVal, oldName) == 0) {
        strcpy(record[ATTRCAT_ATTR_NAME_INDEX].sVal, newName);
        return attrBuffer.setRecord(record, slot);
      }
    }

    attrBlockNum = attrHeader.rblock;
  }

  return E_ATTRNOTEXIST;
}