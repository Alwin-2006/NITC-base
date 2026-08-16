#include "OpenRelTable.h"

#include <cstring>

// Initialize static member
OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];

OpenRelTable::OpenRelTable() {
  // Initialize all entries in the table as free
  for (int i = 0; i < MAX_OPEN; i++) {
    tableMetaInfo[i].free = true;
    strcpy(tableMetaInfo[i].relName, "");
  }

  // Reserve relation and attribute catalog slots.
  tableMetaInfo[RELCAT_RELID].free = false;
  strcpy(tableMetaInfo[RELCAT_RELID].relName, RELCAT_RELNAME);

  tableMetaInfo[ATTRCAT_RELID].free = false;
  strcpy(tableMetaInfo[ATTRCAT_RELID].relName, ATTRCAT_RELNAME);

  // Load the catalog entries into the caches
  // RELATIONCAT has relId = 0 and is stored at RELCAT_BLOCK
  {
    RecBuffer relCatBuffer(RELCAT_BLOCK);
    HeadInfo relCatHeader;
    relCatBuffer.getHeader(&relCatHeader);
    
    // Create cache entry for RELATIONCAT
    RelCacheEntry *relCacheEntry = new RelCacheEntry();
    relCacheEntry->dirty = false;
    relCacheEntry->recId.block = RELCAT_BLOCK;
    relCacheEntry->recId.slot = RELCAT_SLOTNUM_FOR_RELCAT;
    
    // Get the record for RELATIONCAT from the buffer
    Attribute relCatRecord[RELCAT_NO_ATTRS];
    relCatBuffer.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_RELCAT);

    
    
    // Convert record to RelCatEntry
    RelCacheTable::recordToRelCatEntry(relCatRecord, &relCacheEntry->relCatEntry);
    
    // Store in cache at relId = 0
    RelCacheTable::relCache[RELCAT_RELID] = relCacheEntry;
  }

  // ATTRIBUTECAT has relId = 1 and is stored at RELCAT_BLOCK (catalog block), slot 1
  {
    RecBuffer relCatBuffer(RELCAT_BLOCK);
    HeadInfo relCatHeader;
    relCatBuffer.getHeader(&relCatHeader);
    
    // Create cache entry for ATTRIBUTECAT
    RelCacheEntry *relCacheEntry = new RelCacheEntry();
    relCacheEntry->dirty = false;
    relCacheEntry->recId.block = RELCAT_BLOCK;
    relCacheEntry->recId.slot = RELCAT_SLOTNUM_FOR_ATTRCAT;
    
    // Get the record for ATTRIBUTECAT from the buffer
    Attribute attrCatRecord[RELCAT_NO_ATTRS];
    relCatBuffer.getRecord(attrCatRecord, RELCAT_SLOTNUM_FOR_ATTRCAT);
    
    // Convert record to RelCatEntry
    RelCacheTable::recordToRelCatEntry(attrCatRecord, &relCacheEntry->relCatEntry);
    
    // Store in cache at relId = 1
    RelCacheTable::relCache[ATTRCAT_RELID] = relCacheEntry;
  }

  // Load attribute cache entries for RELATIONCAT
  {
    int attrBlockNum = ATTRCAT_BLOCK;
    AttrCacheEntry *attrCacheHead = nullptr;
    
    while (attrBlockNum != -1) {
      RecBuffer attrBuffer(attrBlockNum);
      HeadInfo attrHeader;
      attrBuffer.getHeader(&attrHeader);
      
      // Iterate through all slots in this block
      for (int slot = 0; slot < attrHeader.numEntries; slot++) {
        Attribute attrRecord[ATTRCAT_NO_ATTRS];
        attrBuffer.getRecord(attrRecord, slot);
        
        // Only load attributes for RELATIONCAT
        if (strcmp(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, RELCAT_RELNAME) == 0) {
          // Create new cache entry
          AttrCacheEntry *newEntry = new AttrCacheEntry();
          newEntry->dirty = false;
          newEntry->recId.block = attrBlockNum;
          newEntry->recId.slot = slot;
          newEntry->next = nullptr;
          
          // Convert record to AttrCatEntry
          AttrCacheTable::recordToAttrCatEntry(attrRecord, &newEntry->attrCatEntry);
          
          // Add to linked list
          if (attrCacheHead == nullptr) {
            attrCacheHead = newEntry;
          } else {
            AttrCacheEntry *current = attrCacheHead;
            while (current->next != nullptr) {
              current = current->next;
            }
            current->next = newEntry;
          }
        }
      }
      
      attrBlockNum = attrHeader.rblock;
    }
    
    // Store in attribute cache at relId = 0
    AttrCacheTable::attrCache[RELCAT_RELID] = attrCacheHead;
  }
  
  // Load attribute cache entries for ATTRIBUTECAT
  {
    int attrBlockNum = ATTRCAT_BLOCK;
    AttrCacheEntry *attrCacheHead = nullptr;
    
    while (attrBlockNum != -1) {
      RecBuffer attrBuffer(attrBlockNum);
      HeadInfo attrHeader;
      attrBuffer.getHeader(&attrHeader);
      
      // Iterate through all slots in this block
      for (int slot = 0; slot < attrHeader.numEntries; slot++) {
        Attribute attrRecord[ATTRCAT_NO_ATTRS];
        attrBuffer.getRecord(attrRecord, slot);
        
        // Only load attributes for ATTRIBUTECAT
        if (strcmp(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, ATTRCAT_RELNAME) == 0) {
          // Create new cache entry
          AttrCacheEntry *newEntry = new AttrCacheEntry();
          newEntry->dirty = false;
          newEntry->recId.block = attrBlockNum;
          newEntry->recId.slot = slot;
          newEntry->next = nullptr;
          
          // Convert record to AttrCatEntry
          AttrCacheTable::recordToAttrCatEntry(attrRecord, &newEntry->attrCatEntry);
          
          // Add to linked list
          if (attrCacheHead == nullptr) {
            attrCacheHead = newEntry;
          } else {
            AttrCacheEntry *current = attrCacheHead;
            while (current->next != nullptr) {
              current = current->next;
            }
            current->next = newEntry;
          }
        }
      }
      
      attrBlockNum = attrHeader.rblock;
    }
    
    // Store in attribute cache at relId = 1
    AttrCacheTable::attrCache[ATTRCAT_RELID] = attrCacheHead;
  }
}

OpenRelTable::~OpenRelTable() {

  // close all open relations (from rel-id = 2 onwards. Why?)
  for (int i = 2; i < MAX_OPEN; ++i) {
    if (!tableMetaInfo[i].free) {
      OpenRelTable::closeRel(i); // we will implement this function later
    }
  }

  for(int i = 0; i < MAX_OPEN; ++i) {
    if (RelCacheTable::relCache[i] != nullptr) {
      delete RelCacheTable::relCache[i];
      RelCacheTable::relCache[i] = nullptr;
    }
    if (AttrCacheTable::attrCache[i] != nullptr) {
      AttrCacheEntry *current = AttrCacheTable::attrCache[i];
      while (current != nullptr) {
        AttrCacheEntry *next = current->next;
        delete current;
        current = next;
      }
      AttrCacheTable::attrCache[i] = nullptr;
    }
  }
  // free the memory allocated for rel-id 0 and 1 in the caches
}

int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {
  // Special-case relation and attribute catalogs: always available
  if (strcmp(relName, RELCAT_RELNAME) == 0) {
    return RELCAT_RELID;
  }
  if (strcmp(relName, ATTRCAT_RELNAME) == 0) {
    return ATTRCAT_RELID;
  }

  // Check if relation is already open in the open table
  for (int i = 0; i < MAX_OPEN; i++) {
    if (!tableMetaInfo[i].free && strcmp(tableMetaInfo[i].relName, relName) == 0) {
      return i;
    }
  }

  // Relation not open
  return E_RELNOTOPEN;
}

int OpenRelTable::getFreeOpenRelTableEntry() {
  // Find a free open-table slot. User tables start at rel-id 2.
  for (int i = 2; i < MAX_OPEN; i++) {
    if (tableMetaInfo[i].free) {
      return i;
    }
  }
  // No free slot (cache is full)
  return E_CACHEFULL;
}

int OpenRelTable::openRel(char relName[ATTR_SIZE]) {
  // Check if already open
  int existingRelId = getRelId(relName);
  if (existingRelId != E_RELNOTOPEN) {
    return existingRelId;
  }
  
  // Get a free slot
  int relId = getFreeOpenRelTableEntry();
  if (relId < 0) {
    return relId; // E_CACHEFULL or error
  }
  
  // Find the relation in RELATIONCAT
  RecBuffer relCatBuffer(RELCAT_BLOCK);
  HeadInfo relCatHeader;
  relCatBuffer.getHeader(&relCatHeader);
  
  int foundSlot = -1;
  for (int slot = 0; slot < relCatHeader.numEntries; slot++) {
    Attribute relRecord[RELCAT_NO_ATTRS];
    relCatBuffer.getRecord(relRecord, slot);
    
    if (strcmp(relRecord[RELCAT_REL_NAME_INDEX].sVal, relName) == 0) {
      foundSlot = slot;
      break;
    }
  }
  
  if (foundSlot == -1) {
    return E_RELNOTEXIST;
  }
  
  // Load the relation into cache
  Attribute relRecord[RELCAT_NO_ATTRS];
  relCatBuffer.getRecord(relRecord, foundSlot);
  
  RelCacheEntry *relCacheEntry = new RelCacheEntry();
  relCacheEntry->dirty = false;
  relCacheEntry->recId.block = RELCAT_BLOCK;
  relCacheEntry->recId.slot = foundSlot;
  
  RelCacheTable::recordToRelCatEntry(relRecord, &relCacheEntry->relCatEntry);
  RelCacheTable::relCache[relId] = relCacheEntry;
  
  // Load all attributes for this relation
  int attrBlockNum = ATTRCAT_BLOCK;
  AttrCacheEntry *attrCacheHead = nullptr;
  
  while (attrBlockNum != -1) {
    RecBuffer attrBuffer(attrBlockNum);
    HeadInfo attrHeader;
    attrBuffer.getHeader(&attrHeader);
    
    for (int slot = 0; slot < attrHeader.numEntries; slot++) {
      Attribute attrRecord[ATTRCAT_NO_ATTRS];
      attrBuffer.getRecord(attrRecord, slot);
      
      if (strcmp(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, relName) == 0) {
        AttrCacheEntry *newEntry = new AttrCacheEntry();
        newEntry->dirty = false;
        newEntry->recId.block = attrBlockNum;
        newEntry->recId.slot = slot;
        newEntry->next = nullptr;
        
        AttrCacheTable::recordToAttrCatEntry(attrRecord, &newEntry->attrCatEntry);
        
        if (attrCacheHead == nullptr) {
          attrCacheHead = newEntry;
        } else {
          AttrCacheEntry *current = attrCacheHead;
          while (current->next != nullptr) {
            current = current->next;
          }
          current->next = newEntry;
        }
      }
    }
    
    attrBlockNum = attrHeader.rblock;
  }
  
  AttrCacheTable::attrCache[relId] = attrCacheHead;
  
  // Mark as open in tableMetaInfo
  tableMetaInfo[relId].free = false;
  strcpy(tableMetaInfo[relId].relName, relName);
  
  return relId;
}

int OpenRelTable::closeRel(int relId) {
  // Check if valid relId
  if (relId < 0 || relId >= MAX_OPEN) {
    return E_OUTOFBOUND;
  }

  // Do not allow closing the system catalogs directly
  if (relId == RELCAT_RELID || relId == ATTRCAT_RELID) {
    return E_NOTPERMITTED;
  }

  // Check if open
  if (tableMetaInfo[relId].free) {
    return E_RELNOTOPEN;
  }

  // Write back dirty entries if needed (not implemented in this stage)


  // Free the open-table slot
  tableMetaInfo[relId].free = true;
  strcpy(tableMetaInfo[relId].relName, "");

  // Clear cache entries
  if (RelCacheTable::relCache[relId] != nullptr) {
    delete RelCacheTable::relCache[relId];
    RelCacheTable::relCache[relId] = nullptr;
  }

  if (AttrCacheTable::attrCache[relId] != nullptr) {
    AttrCacheEntry *current = AttrCacheTable::attrCache[relId];
    while (current != nullptr) {
      AttrCacheEntry *next = current->next;
      delete current;
      current = next;
    }
    AttrCacheTable::attrCache[relId] = nullptr;
  }

  return SUCCESS;
}
