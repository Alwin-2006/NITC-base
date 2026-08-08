#include "BlockBuffer.h"

#include <cstdlib>
#include <cstring>


BlockBuffer::BlockBuffer(int blockNum) {
  this->blockNum = blockNum;
}

RecBuffer::RecBuffer(int blockNum) : BlockBuffer::BlockBuffer(blockNum) {}

int BlockBuffer::getHeader(struct HeadInfo *head) {
  unsigned char buffer[BLOCK_SIZE];

  int ret = Disk::readBlock(buffer, this->blockNum);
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

  // read the block at blockNum into a buffer
  unsigned char buffer[BLOCK_SIZE];
  ret = Disk::readBlock(buffer, this->blockNum);
  if (ret != SUCCESS) {
    return ret;
  }

  int recordSize = attrCount * ATTR_SIZE;
  unsigned char *slotPointer = buffer + HEADER_SIZE + slotCount + (recordSize * slotNum);

  // load the record into the rec data structure
  memcpy(rec, slotPointer, recordSize);

  return SUCCESS;
}
1
int RecBuffer::setRecord(union Attribute *rec, int slotNum) {
  struct HeadInfo head;

  int ret = this->getHeader(&head);
  if (ret != SUCCESS) {
    return ret;
  }

  int attrCount = head.numAttrs;
  int slotCount = head.numSlots;
  int recordSize = attrCount * ATTR_SIZE;

  unsigned char buffer[BLOCK_SIZE];
  ret = Disk::readBlock(buffer, this->blockNum);
  if (ret != SUCCESS) {
    return ret;
  }

  unsigned char *slotPointer = buffer + HEADER_SIZE + slotCount + (recordSize * slotNum);
  memcpy(slotPointer, rec, recordSize);

  return Disk::writeBlock(buffer, this->blockNum);
}