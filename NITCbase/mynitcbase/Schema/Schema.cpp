#include "Schema.h"

#include <cmath>
#include <cstring>

int Schema::openRel(char relName[ATTR_SIZE]) {
  int ret = OpenRelTable::openRel(relName);

  // the OpenRelTable::openRel() function returns the rel-id if successful
  // a valid rel-id will be within the range 0 <= relId < MAX_OPEN and any
  // error codes will be negative
  if(ret >= 0){
    return SUCCESS;
  }

  //otherwise it returns an error message
  return ret;
}

int Schema::closeRel(char relName[ATTR_SIZE]) {
  if (strcmp(relName, "RELATIONCAT") == 0 || strcmp(relName, "ATTRIBUTECAT") == 0) {
    return E_NOTPERMITTED;
  }

  // this function returns the rel-id of a relation if it is open or
  // E_RELNOTOPEN if it is not. we will implement this later.
  int relId = OpenRelTable::getRelId(relName);

  if (relId == E_RELNOTOPEN) {
    return E_RELNOTOPEN;
  }

  return OpenRelTable::closeRel(relId);
}

int Schema::renameRel(char oldRelName[ATTR_SIZE], char newRelName[ATTR_SIZE]) {
  // Check if relation is system catalog (not permitted)
  if (strcmp(oldRelName, "RELATIONCAT") == 0 || strcmp(oldRelName, "ATTRIBUTECAT") == 0) {
    return E_NOTPERMITTED;
  }

  if (strcmp(newRelName, "RELATIONCAT") == 0 || strcmp(newRelName, "ATTRIBUTECAT") == 0) {
    return E_NOTPERMITTED;
  }

  // Check if the relation is not open
  int relId = OpenRelTable::getRelId(oldRelName);
  if (relId != E_RELNOTOPEN) {
    // Relation is open, cannot rename
    return E_RELOPEN;
  }

  // Call BlockAccess layer to perform the rename
  return BlockAccess::renameRelation(oldRelName, newRelName);
}

int Schema::renameAttr(char relName[ATTR_SIZE], char oldAttrName[ATTR_SIZE], char newAttrName[ATTR_SIZE]) {
  // Check if relation is system catalog (not permitted)
  if (strcmp(relName, "RELATIONCAT") == 0 || strcmp(relName, "ATTRIBUTECAT") == 0) {
    return E_NOTPERMITTED;
  }

  // Check if the relation is not open
  int relId = OpenRelTable::getRelId(relName);
  if (relId != E_RELNOTOPEN) {
    // Relation is open, cannot rename attribute
    return E_RELOPEN;
  }

  // Call BlockAccess layer to perform the rename
  return BlockAccess::renameAttribute(relName, oldAttrName, newAttrName);
}
