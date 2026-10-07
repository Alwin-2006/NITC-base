#include "AttrCacheTable.h"

#include <cstring>

// Initialize static member
AttrCacheEntry *AttrCacheTable::attrCache[MAX_OPEN] = {nullptr};

void AttrCacheTable::recordToAttrCatEntry(union Attribute record[ATTRCAT_NO_ATTRS], AttrCatEntry *attrCatEntry) {
  // Extract relation name
  strcpy(attrCatEntry->relName, record[ATTRCAT_REL_NAME_INDEX].sVal);

  // Extract attribute name
  strcpy(attrCatEntry->attrName, record[ATTRCAT_ATTR_NAME_INDEX].sVal);

  // Extract attribute type
  attrCatEntry->attrType = (int)record[ATTRCAT_ATTR_TYPE_INDEX].nVal;

  // Extract primary flag
  attrCatEntry->primaryFlag = (bool)record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal;

  // Extract root block
  attrCatEntry->rootBlock = (int)record[ATTRCAT_ROOT_BLOCK_INDEX].nVal;

  // Extract offset
  attrCatEntry->offset = (int)record[ATTRCAT_OFFSET_INDEX].nVal;
}

void AttrCacheTable::attrCatEntryToRecord(AttrCatEntry *attrCatEntry, union Attribute record[ATTRCAT_NO_ATTRS]) {
  memset(record, 0, sizeof(union Attribute) * ATTRCAT_NO_ATTRS);

  strcpy(record[ATTRCAT_REL_NAME_INDEX].sVal, attrCatEntry->relName);
  strcpy(record[ATTRCAT_ATTR_NAME_INDEX].sVal, attrCatEntry->attrName);
  record[ATTRCAT_ATTR_TYPE_INDEX].nVal = attrCatEntry->attrType;
  record[ATTRCAT_PRIMARY_FLAG_INDEX].nVal = attrCatEntry->primaryFlag ? 1 : 0;
  record[ATTRCAT_ROOT_BLOCK_INDEX].nVal = attrCatEntry->rootBlock;
  record[ATTRCAT_OFFSET_INDEX].nVal = attrCatEntry->offset;
}

int AttrCacheTable::getAttrCatEntry(int relId, int attrOffset, AttrCatEntry *attrCatBuf) {
  // Check if relId is valid
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  // Check if the cache entry exists
  if (attrCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  // Traverse the linked list to find the attribute with matching offset
  AttrCacheEntry *current = attrCache[relId];
  while (current != nullptr) {
    if (current->attrCatEntry.offset == attrOffset) {
      // Copy the entry to the buffer
      memcpy(attrCatBuf, &current->attrCatEntry, sizeof(AttrCatEntry));
      return SUCCESS;
    }
    current = current->next;
  }

  return E_ATTRNOTEXIST;
}

int AttrCacheTable::getAttrCatEntry(int relId, char attrName[ATTR_SIZE], AttrCatEntry *attrCatBuf) {

  if(relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  if(attrCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  AttrCacheEntry *current = attrCache[relId];
  while(current != nullptr)
  {
    if (strcmp(current->attrCatEntry.attrName, attrName) == 0)
    {
      // copy that Attribute Catalog entry in the Attribute Cache Table to
      // attrCatBuf.
      memcpy(attrCatBuf, &current->attrCatEntry, sizeof(AttrCatEntry));

      return SUCCESS;
    }
    current = current->next;
  }

  return E_ATTRNOTEXIST;
}

int AttrCacheTable::setAttrCatEntry(int relId, char attrName[ATTR_SIZE], AttrCatEntry *attrCatBuf) {
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  if (attrCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  AttrCacheEntry *current = attrCache[relId];
  while (current != nullptr) {
    if (strcmp(current->attrCatEntry.attrName, attrName) == 0) {
      current->attrCatEntry = *attrCatBuf;
      current->dirty = true;
      return SUCCESS;
    }
    current = current->next;
  }

  return E_ATTRNOTEXIST;
}

int AttrCacheTable::setAttrCatEntry(int relId, int attrOffset, AttrCatEntry *attrCatBuf) {
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  if (attrCache[relId] == nullptr) {
    return E_RELNOTOPEN;
  }

  AttrCacheEntry *current = attrCache[relId];
  while (current != nullptr) {
    if (current->attrCatEntry.offset == attrOffset) {
      current->attrCatEntry = *attrCatBuf;
      current->dirty = true;
      return SUCCESS;
    }
    current = current->next;
  }

  return E_ATTRNOTEXIST;
}