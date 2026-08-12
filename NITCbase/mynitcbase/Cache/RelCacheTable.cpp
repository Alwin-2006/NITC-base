#include "RelCacheTable.h"

#include <cstring>
// Initialize static member
RelCacheEntry *RelCacheTable::relCache[MAX_OPEN] = {nullptr};

void RelCacheTable::recordToRelCatEntry(union Attribute record[RELCAT_NO_ATTRS], RelCatEntry *relCatEntry) {
  // Extract relation name
  strcpy(relCatEntry->relName, record[RELCAT_REL_NAME_INDEX].sVal);
  
  // Extract number of attributes
  relCatEntry->numAttrs = (int)record[RELCAT_NO_ATTRIBUTES_INDEX].nVal;
  
  // Extract number of records
  relCatEntry->numRecs = (int)record[RELCAT_NO_RECORDS_INDEX].nVal;
  
  // Extract first block
  relCatEntry->firstBlk = (int)record[RELCAT_FIRST_BLOCK_INDEX].nVal;
  
  // Extract last block
  relCatEntry->lastBlk = (int)record[RELCAT_LAST_BLOCK_INDEX].nVal;
  
  // Extract number of slots per block
  relCatEntry->numSlotsPerBlk = (int)record[RELCAT_NO_SLOTS_PER_BLOCK_INDEX].nVal;
}

int RelCacheTable::getRelCatEntry(int relId, RelCatEntry *relCatBuf) {
  // Check if relId is valid
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }
  
  // Check if the cache entry exists
  if (relCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }
  
  // Copy the cached entry to the buffer
  memcpy(relCatBuf, &relCache[relId]->relCatEntry, sizeof(RelCatEntry));
  
  return SUCCESS;
}