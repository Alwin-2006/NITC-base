#include "BlockAccess.h"

#include <cstring>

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
                return RecId{-1, -1};  // return an invalid record id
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