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


BlockBuffer::BlockBuffer(int blockNum) {
  this->blockNum = blockNum;
}

RecBuffer::RecBuffer(int blockNum) : BlockBuffer::BlockBuffer(blockNum) {}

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

    unsigned char *slotptr = bufferPtr + HEADER_SIZE;
    HeadInfo head;
    ret = this->getHeader(&head);
    if (ret != SUCCESS) {   
        return ret;
    }

    /* get the starting address of the buffer containing the block using
       loadBlockAndGetBufferPtr(&bufferPtr). */

    // if loadBlockAndGetBufferPtr(&bufferPtr) != SUCCESS
        // return the value returned by the call.

    // get the header of the block using the getHeader() function

    int numSlots = head.numSlots;  // the number of slots in the block

    memcpy(slotMap, slotptr, numSlots);
    return SUCCESS;
    // the slotmap starts at bufferPtr + HEADER_SIZE. Copy the contents of the
    // slotmap in the buffer to the argument `slotMap`.
    // Note that size of slotmap is `numSlots`

    // return SUCCESS
}