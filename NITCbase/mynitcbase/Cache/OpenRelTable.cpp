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
  // Write back all dirty cache entries to disk
  // Not implementing write-back in this stage
}
