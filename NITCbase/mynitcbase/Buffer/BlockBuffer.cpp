#include "BlockBuffer.h"

#include <cstdlib>
#include <cstring>

int compareAttrs(Attribute attr1, Attribute attr2, int attrType) {
  if (attrType == STRING) {
    return strcmp(attr1.sVal, attr2.sVal);
  }

  if (attrType == NUMBER) {
    if (attr1.nVal < attr2.nVal) {
      return -1;
    } else if (attr1.nVal == attr2.nVal) {
      return 0;
    } else {
      return 1;
    }
  }

  return 0;
}

BlockBuffer::BlockBuffer(char blockType) {
  int mappedType = blockType;

  if (blockType == 'R' || blockType == 'r') {
    mappedType = REC;
  } else if (blockType == 'I' || blockType == 'i') {
    mappedType = IND_LEAF;
  }

  this->blockNum = this->getFreeBlock(mappedType);
}

BlockBuffer::BlockBuffer(int blockNum) {
  this->blockNum = blockNum;
}

RecBuffer::RecBuffer() : BlockBuffer('R') {}

RecBuffer::RecBuffer(int blockNum) : BlockBuffer::BlockBuffer(blockNum) {}

int BlockBuffer::getBlockNum() {
  return this->blockNum;
}

int BlockBuffer::loadBlockAndGetBufferPtr(unsigned char **buffPtr) {
  // Check if blockNum is already in buffer
  int bufferNum = StaticBuffer::getBufferNum(this->blockNum);

  if (bufferNum == E_BLOCKNOTINBUFFER) {
    // Block not in buffer, get a free buffer and load from disk
    bufferNum = StaticBuffer::getFreeBuffer(this->blockNum);
    if (bufferNum < 0) {
      return bufferNum;
    }

    // Load block from disk into buffer
    unsigned char *bufPtr = StaticBuffer::blocks[bufferNum];
    int ret = Disk::readBlock(bufPtr, this->blockNum);
    if (ret != SUCCESS) {
      return ret;
    }
  } else {
    // Block is already in buffer, increment its timestamp
    StaticBuffer::metainfo[bufferNum].timeStamp = 0;
  }

  // Return pointer to buffer block
  *buffPtr = StaticBuffer::blocks[bufferNum];
  return SUCCESS;
}

int BlockBuffer::getHeader(struct HeadInfo *head) {
  unsigned char *buffer;

  int ret = this->loadBlockAndGetBufferPtr(&buffer);
  if (ret != SUCCESS) {
    return ret;
  }

  memcpy(head, buffer, HEADER_SIZE);
  return SUCCESS;
}

int BlockBuffer::setHeader(struct HeadInfo *head) {
  unsigned char *buffer;

  int ret = this->loadBlockAndGetBufferPtr(&buffer);
  if (ret != SUCCESS) {
    return ret;
  }

  memcpy(buffer, head, HEADER_SIZE);
  return StaticBuffer::setDirtyBit(this->blockNum);
}

int BlockBuffer::setBlockType(int blockType) {
  if (this->blockNum < 0 || this->blockNum >= DISK_BLOCKS) {
    return E_OUTOFBOUND;
  }

  if (blockType < UNUSED_BLK || blockType > BMAP) {
    return E_INVALID;
  }

  StaticBuffer::blockAllocMap[this->blockNum] = (unsigned char)blockType;
  return SUCCESS;
}

int BlockBuffer::getFreeBlock(int blockType) {
  if (blockType < UNUSED_BLK || blockType > BMAP) {
    return E_INVALID;
  }

  for (int blockNum = 0; blockNum < DISK_BLOCKS; blockNum++) {
    if (StaticBuffer::getStaticBlockType(blockNum) == UNUSED_BLK) {
      StaticBuffer::blockAllocMap[blockNum] = (unsigned char)blockType;
      return blockNum;
    }
  }

  return E_DISKFULL;
}

void BlockBuffer::releaseBlock() {
  for (int i = 0; i < BUFFER_CAPACITY; i++) {
    if (!StaticBuffer::metainfo[i].free && StaticBuffer::metainfo[i].blockNum == this->blockNum) {
      StaticBuffer::metainfo[i].free = true;
      StaticBuffer::metainfo[i].dirty = false;
      StaticBuffer::metainfo[i].blockNum = -1;
      StaticBuffer::metainfo[i].timeStamp = -1;
      break;
    }
  }

  if (this->blockNum >= 0 && this->blockNum < DISK_BLOCKS) {
    StaticBuffer::blockAllocMap[this->blockNum] = UNUSED_BLK;
  }
}

// load the record at slotNum into the argument pointer rec
int RecBuffer::getRecord(union Attribute *rec, int slotNum) {
  struct HeadInfo head;
  int ret = this->getHeader(&head);
  if (ret != SUCCESS) {
    return ret;
  }

  int attrCount = head.numAttrs;
  int slotCount = head.numSlots;

  // get pointer to buffer block
  unsigned char *buffer;
  ret = this->loadBlockAndGetBufferPtr(&buffer);
  if (ret != SUCCESS) {
    return ret;
  }

  int recordSize = attrCount * ATTR_SIZE;
  unsigned char *slotPointer = buffer + HEADER_SIZE + slotCount + (recordSize * slotNum);

  // load the record into the rec data structure
  memcpy(rec, slotPointer, recordSize);

  return SUCCESS;
}

int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
  struct HeadInfo head;

  int ret = this->getHeader(&head);
  if (ret != SUCCESS) {
    return ret;
  }

  int attrCount = head.numAttrs;
  int slotCount = head.numSlots;
  int recordSize = attrCount * ATTR_SIZE;

  unsigned char *buffer;
  ret = this->loadBlockAndGetBufferPtr(&buffer);
  if (ret != SUCCESS) {
    return ret;
  }

  unsigned char *slotPointer = buffer + HEADER_SIZE + slotCount + (recordSize * slotNum);
  memcpy(slotPointer, rec, recordSize);

  // Set dirty bit for this buffer block
  return StaticBuffer::setDirtyBit(this->blockNum);
}

int RecBuffer::getSlotMap(unsigned char *slotMap) {
  unsigned char *bufferPtr;

  int ret = this->loadBlockAndGetBufferPtr(&bufferPtr);
  if (ret != SUCCESS) {
    return ret;
  }

  HeadInfo head;
  ret = this->getHeader(&head);
  if (ret != SUCCESS) {
    return ret;
  }

  int numSlots = head.numSlots;
  if (numSlots <= 0 || numSlots > BLOCK_SIZE) {
    return E_INVALID;
  }

  unsigned char *slotptr = bufferPtr + HEADER_SIZE;
  memcpy(slotMap, slotptr, numSlots);
  return SUCCESS;
}

int RecBuffer::setSlotMap(unsigned char *slotMap) {
  unsigned char *bufferPtr;

  int ret = this->loadBlockAndGetBufferPtr(&bufferPtr);
  if (ret != SUCCESS) {
    return ret;
  }

  HeadInfo head;
  ret = this->getHeader(&head);
  if (ret != SUCCESS) {
    return ret;
  }

  unsigned char *slotptr = bufferPtr + HEADER_SIZE;
  memcpy(slotptr, slotMap, head.numSlots);
  return StaticBuffer::setDirtyBit(this->blockNum);
}