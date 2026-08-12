#include "StaticBuffer.h"

#include <cstdlib>
#include <cstring>
#include <iostream>

unsigned char StaticBuffer::blocks[BUFFER_CAPACITY][BLOCK_SIZE];
BufferMetaInfo StaticBuffer::metainfo[BUFFER_CAPACITY];
unsigned char StaticBuffer::blockAllocMap[DISK_BLOCKS];

StaticBuffer::StaticBuffer() {
  // initialize metaInfo of all the buffer blocks with free:true, dirty:false,
  // blockNum:-1, and timeStamp:-1.
  for (int i = 0; i < BUFFER_CAPACITY; i++) {
    metainfo[i].free = true;
    metainfo[i].dirty = false;
    metainfo[i].blockNum = -1;
    metainfo[i].timeStamp = -1;
  }

  // copy Block Allocation Map blocks from disk to blockAllocMap using Disk::readBlock()
  unsigned char mapBlock[BLOCK_SIZE];
  for (int i = 0; i < BLOCK_ALLOCATION_MAP_SIZE; i++) {
    int ret = Disk::readBlock(mapBlock, i);
    if (ret != SUCCESS) {
      std::cerr << "Error reading block allocation map from disk." << std::endl;
      return;
    }

    memcpy(blockAllocMap + (i * BLOCK_SIZE), mapBlock, BLOCK_SIZE);
  }
}

StaticBuffer::~StaticBuffer() {
  // copy blockAllocMap to Block Allocation Map blocks in the disk using Disk::writeBlock().
  for (int i = 0; i < BLOCK_ALLOCATION_MAP_SIZE; i++) {
    unsigned char buffer[BLOCK_SIZE];
    memcpy(buffer, blockAllocMap + (i * BLOCK_SIZE), BLOCK_SIZE);

    int ret = Disk::writeBlock(buffer, i);
    if (ret != SUCCESS) {
      std::cerr << "Error writing block allocation map to disk." << std::endl;
    }
  }

  /* iterate through all the metaInfo entries,
    write back buffer blocks with meta-info as free:false,dirty:true using Disk::writeBlock().*/
  for (int i = 0; i < BUFFER_CAPACITY; i++) {
    if (!metainfo[i].free && metainfo[i].dirty && metainfo[i].blockNum >= 0) {
      int ret = Disk::writeBlock(blocks[i], metainfo[i].blockNum);
      if (ret != SUCCESS) {
        std::cerr << "Error writing dirty buffer block to disk." << std::endl;
      }
    }
  }
}

int StaticBuffer::getStaticBlockType(int blockNum){
    // Check if blockNum is valid (non zero and less than number of disk blocks)
    // and return E_OUTOFBOUND if not valid.
    if(blockNum < 0 || blockNum >= DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }

    return (int)blockAllocMap[blockNum];

    // Access the entry in block allocation map corresponding to the blockNum argument
    // and return the block type after type casting to integer.
}
int StaticBuffer::setDirtyBit(int blockNum) {
  if (blockNum < 0 || blockNum >= DISK_BLOCKS) {
    return E_OUTOFBOUND;
  }

  for (int i = 0; i < BUFFER_CAPACITY; i++) {
    if (!metainfo[i].free && metainfo[i].blockNum == blockNum) {
      metainfo[i].dirty = true;
      return SUCCESS;
    }
  }

  return E_BLOCKNOTINBUFFER;
}

int StaticBuffer::getBufferNum(int blockNum){
    // Check if blockNum is valid (non zero and less than number of disk blocks)
    // and return E_OUTOFBOUND if not valid.
    
    if(blockNum < 0 || blockNum >= DISK_BLOCKS) {
        return E_OUTOFBOUND;
    }
    for (int i = 0; i < BUFFER_CAPACITY; i++) {
    if (!metainfo[i].free && metainfo[i].blockNum == blockNum) {
      return i;
    }
  }
  return E_BLOCKNOTINBUFFER;
}

int StaticBuffer::getFreeBuffer(int blockNum){
    // Check if blockNum is valid (non zero and less than DISK_BLOCKS)
    // and return E_OUTOFBOUND if not valid.
    if(blockNum < 0 || blockNum >= DISK_BLOCKS) return E_OUTOFBOUND;
    
    // increase the timeStamp in metaInfo of all occupied buffers.
    for(int i = 0; i < BUFFER_CAPACITY; i++){
      if(!metainfo[i].free) metainfo[i].timeStamp++;
    }

    // let bufferNum be used to store the buffer number of the free/freed buffer.
    int bufferNum = -1;
    int evicted_block = 0;

    // iterate through metainfo and check if there is any buffer free
    for(int i = 0; i < BUFFER_CAPACITY; i++){
      if(metainfo[i].free){
        bufferNum = i;
        break;
      }
      // find the buffer with the largest timestamp
      if(metainfo[i].timeStamp > metainfo[evicted_block].timeStamp){
        evicted_block = i;
      }
    }

    // if a free buffer is not available,
    if(bufferNum == -1){
      bufferNum = evicted_block;
      // IF IT IS DIRTY, write back to the disk using Disk::writeBlock()
      if(metainfo[bufferNum].dirty){
        Disk::writeBlock(blocks[bufferNum], metainfo[bufferNum].blockNum);
      }
    }

    // update the metaInfo entry corresponding to bufferNum with
    // free:false, dirty:false, blockNum:the input block number, timeStamp:0.
    metainfo[bufferNum].free = false;
    metainfo[bufferNum].dirty = false;
    metainfo[bufferNum].blockNum = blockNum;
    metainfo[bufferNum].timeStamp = 0;

    // return the bufferNum.
    return bufferNum;
}