#include "Algebra.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

bool isNumber(char *str);


/* used to select all the records that satisfy a condition.
the arguments of the function are
- srcRel - the source relation we want to select from
- targetRel - the relation we want to select into. (ignore for now)
- attr - the attribute that the condition is checking
- op - the operator of the condition
- strVal - the value that we want to compare against (represented as a string)
*/
int Algebra::select(char srcRel[ATTR_SIZE], char targetRel[ATTR_SIZE], char attr[ATTR_SIZE], int op, char strVal[ATTR_SIZE]) {
  int srcRelId = OpenRelTable::getRelId(srcRel);
  if (srcRelId == E_RELNOTOPEN) {
    return E_RELNOTOPEN;
  }

  AttrCatEntry attrCatEntry;
  int ret = AttrCacheTable::getAttrCatEntry(srcRelId, attr, &attrCatEntry);
  if (ret != SUCCESS) {
    return ret;
  }


  /*** Convert strVal (string) to an attribute of data type NUMBER or STRING ***/
  int type = attrCatEntry.attrType;
  Attribute attrVal;
  if (type == NUMBER) {
    if (isNumber(strVal)) {
      attrVal.nVal = atof(strVal);
    } else {
      return E_ATTRTYPEMISMATCH;
    }
  } else if (type == STRING) {
    strcpy(attrVal.sVal, strVal);
  }

  /*** Selecting records from the source relation ***/

  RelCacheTable::resetSearchIndex(srcRelId);

  RelCatEntry relCatEntry;
  ret = RelCacheTable::getRelCatEntry(srcRelId, &relCatEntry);
  if (ret != SUCCESS) {
    return ret;
  }

  /************************
  The following code prints the contents of a relation directly to the output
  console. Direct console output is not permitted by the actual the NITCbase
  specification and the output can only be inserted into a new relation. We will
  be modifying it in the later stages to match the specification.
  ************************/

  printf("|");
  for (int i = 0; i < relCatEntry.numAttrs; ++i) {
    AttrCatEntry attrCatEntryAtOffset;
    ret = AttrCacheTable::getAttrCatEntry(srcRelId, i, &attrCatEntryAtOffset);
    if (ret != SUCCESS) {
      return ret;
    }

    printf(" %s |", attrCatEntryAtOffset.attrName);
  }
  printf("\n");

  while (true) {
    RecId searchRes = BlockAccess::linearSearch(srcRelId, attr, attrVal, op);

    if (searchRes.block != -1 && searchRes.slot != -1) {

      RecBuffer recBuffer(searchRes.block);
      Attribute record[125];
      ret = recBuffer.getRecord(record, searchRes.slot);
      if (ret != SUCCESS) {
        return ret;
      }

      printf("|");
      for (int i = 0; i < relCatEntry.numAttrs; ++i) {
        AttrCatEntry attrCatEntryAtOffset;
        ret = AttrCacheTable::getAttrCatEntry(srcRelId, i, &attrCatEntryAtOffset);
        if (ret != SUCCESS) {
          return ret;
        }

        if (attrCatEntryAtOffset.attrType == NUMBER) {
          printf(" %f |", record[i].nVal);
        } else {
          printf(" %s |", record[i].sVal);
        }
      }
      printf("\n");

    } else {
      break;
    }
  }

  return SUCCESS;
}

int Algebra::insert(char relName[ATTR_SIZE], int numberOfAttributes, char record[][ATTR_SIZE]) {
  int relId = OpenRelTable::getRelId(relName);
  if (relId == E_RELNOTOPEN) {
    return E_RELNOTOPEN;
  }

  RelCatEntry relCatEntry;
  int ret = RelCacheTable::getRelCatEntry(relId, &relCatEntry);
  if (ret != SUCCESS) {
    return ret;
  }

  if (numberOfAttributes != relCatEntry.numAttrs) {
    return E_NATTRMISMATCH;
  }

  Attribute values[125];
  memset(values, 0, sizeof(values));

  for (int i = 0; i < numberOfAttributes; i++) {
    AttrCatEntry attrCatEntry;
    ret = AttrCacheTable::getAttrCatEntry(relId, i, &attrCatEntry);
    if (ret != SUCCESS) {
      return ret;
    }

    if (attrCatEntry.attrType == NUMBER) {
      if (!isNumber(record[i])) {
        return E_ATTRTYPEMISMATCH;
      }
      values[i].nVal = atof(record[i]);
    } else {
      memset(values[i].sVal, 0, ATTR_SIZE);
      strcpy(values[i].sVal, record[i]);
    }
  }

  return BlockAccess::insert(relId, values);
}


// will return if a string can be parsed as a floating point number
bool isNumber(char *str) {
  int len;
  float ignore;
  /*
    sscanf returns the number of elements read, so if there is no float matching
    the first %f, ret will be 0, else it'll be 1

    %n gets the number of characters read. this scanf sequence will read the
    first float ignoring all the whitespace before and after. and the number of
    characters read that far will be stored in len. if len == strlen(str), then
    the string only contains a float with/without whitespace. else, there's other
    characters.
  */
  int ret = sscanf(str, "%f %n", &ignore, &len);
  return ret == 1 && len == strlen(str);
}
