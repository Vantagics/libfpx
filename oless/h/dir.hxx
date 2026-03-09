//-------------------------------------------------------------------
//
//  For conditions of distribution and use, see copyright notice
//  in Flashpix.h 
// 
//  Copyright (c) 1999 Digital Imaging Group, Inc.
// 
//  Contents:   Directory header for Mstream project
//
//  Classes:    CDirEntry - Information on a single stream
//              CDirSect - Sector sized array of DirEntry
//              CDirVector - Resizable array of CDirSect
//              CDirectory - Grouping of DirSectors
//
//  Notes:      Properties and storage elements are kept in the same
//              child list so the *ChildProp functions are unused.  1/18/93
//
//--------------------------------------------------------------------




#include "msf.hxx"
#include "owchar.h"
#include "vect.hxx"


#ifndef __DIR_HXX__
#define __DIR_HXX__


#define DIR_HIT 0x01


struct SPreDirEntry
{
protected:
    CDfName _dfn;   //  Name (word-aligned)
    BYTE  _mse;   //  STGTY_...
    BYTE  _bflags;

    DFSID   _sidLeftSib;  //  Siblings
    DFSID   _sidRightSib; //  Siblings

    DFSID   _sidChild;  //  Storage - Child list
    GUID  _clsId;   //  Storage - Class id
    DWORD _dwUserFlags; //  Storage - User flags
    TIME_T  _time[2]; //  Storage - time stamps

    SECT  _sectStart; //  Stream - start
    ULONG _ulSize;  //  Stream - size

    //DFPROPTYPE  _dptPropType; //  Property - type
};


#define STGTY_INVALID 0
#define STGTY_ROOT 5

// Macros which tell whether a direntry has stream fields,
// storage fields or property fields
#define STREAMLIKE(mse) \
    (((mse) & STGTY_REAL) == STGTY_STREAM || (mse) == STGTY_ROOT)
#define STORAGELIKE(mse) \
    (((mse) & STGTY_REAL) == STGTY_STORAGE || (mse) == STGTY_ROOT)

//+----------------------------------------------------------------------
//
//      Class:      CDirEntry (de)
//
//      Purpose:    Holds information on one stream
//
//      Interface:  GetName - returns name of stream
//                  GetStart - return first sector for stream
//                  GetSize - returns size of stream
//                  GetFlags - returns flag byte
//
//                  SetName - sets name
//                  SetStart - sets first sector
//                  SetSize - sets size
//                  SetFlags - sets flag byte
//
//                  IsFree - returns 1 if element is not in use
//                  IsEntry - returns 1 is element name matches argument
//
//      Notes:      B-flat,C-sharp
//
//-----------------------------------------------------------------------
const unsigned int CBDIRPAD = (unsigned int)DIRENTRYSIZE - (unsigned int)sizeof(SPreDirEntry);

//  DirEntry bit flags are used for the following private state

//  Usage   Bit

#define DECOLORBIT  0x01
#define DERESERVED  0xfe

typedef enum
{
    DE_RED = 0,
    DE_BLACK = 1
} DECOLOR;

class CDirEntry: private SPreDirEntry
{

public:
     CDirEntry();

    inline void  Init(MSENTRYFLAGS mse);

    inline CDfName const *  GetName() const;
    inline SECT  GetStart() const;
    inline ULONG  GetSize() const;
    inline DFSID  GetLeftSib() const;
    inline DFSID  GetRightSib() const;
    inline DFSID  GetChild() const;
    inline MSENTRYFLAGS  GetFlags() const;
    inline DECOLOR  GetColor() const;
    inline TIME_T  GetTime(WHICHTIME tt) const;
    inline GUID  GetClassId() const;
    inline DWORD  GetUserFlags() const;

    inline void  SetName(const CDfName *pdfn);
    inline void  SetStart(const SECT);
    inline void  SetSize(const ULONG);
    inline void  SetLeftSib(const DFSID);
    inline void  SetRightSib(const DFSID);
    inline void  SetChild(const DFSID);
    inline void  SetFlags(const MSENTRYFLAGS mse);
    inline void  SetColor(DECOLOR);
    inline void  SetTime(WHICHTIME tt, TIME_T nt);
    inline void  SetClassId(GUID cls);
    inline void  SetUserFlags(DWORD dwUserFlags, DWORD dwMask);

    inline BOOL  IsFree() const;
    inline BOOL  IsEntry(CDfName const *pdfn) const;
    inline void  ByteSwap(void);

private:
    inline BYTE  GetBitFlags() const;
    inline void  SetBitFlags(BYTE bValue, BYTE bMask);

    BYTE  _bpad[CBDIRPAD];  // do not remove, bad things will happen!
};

//+-------------------------------------------------------------------------
//
//  Class:      CDirSect (ds)
//
//  Purpose:    Provide sector sized block of DirEntries
//
//  Interface:
//
//  Notes:
//
//--------------------------------------------------------------------------

    
class CDirSect
{
public:
    SCODE  Init(USHORT cbSector);

    inline CDirEntry*  GetEntry(DIROFFSET iEntry);
    inline void ByteSwap(USHORT cbSector);
    
private:
     // GetEntries() relies on the fact, there are no data
     // fields in the class...
     inline CDirEntry* GetEntries(void) const;
};

inline CDirEntry * CDirSect::GetEntries(void) const
{
	return (CDirEntry *)this;
}

//+-------------------------------------------------------------------------
//
//  Class:      CDirVector (dv)
//
//  Purpose:    Provide resizable array of DirSectors.
//
//  Interface:
//
//  Notes:
//
//--------------------------------------------------------------------------

class CDirVector: public CPagedVector
{
public:
    inline  CDirVector(USHORT cbSector);
    inline  ~CDirVector() {}  

    inline SCODE  GetTable(
            const DIRINDEX iTable,
            const DWORD dwFlags,
            CDirSect **ppds);
    inline USHORT  GetSectorSize(void) const
    { return _cbSector; }

private:
    const USHORT _cbSector;    
#ifdef _MSC_VER
#pragma warning(disable:4512)
// since there is a const member, there should be no assignment operator
#endif // _MSC_VER
};
#ifdef _MSC_VER
#pragma warning(default:4512)
// since there is a const member, there should be no assignment operator
#endif // _MSC_VER

//+----------------------------------------------------------------------
//
//      Class:      CDirectory (dir)
//
//      Purpose:    Main interface for directory functionality
//
//      Interface:  GetFree - returns an DFSID for a free DirEntry
//                  Find - finds its argument in the directory list
//                  SetEntry - sets up a DirEntry and writes out its sector
//                  GetName - returns the name of a DirEntry
//                  GetStart - returns the start sector of a DirEntry
//                  GetSize - returns the size of a DirEntry
//                  GetFlags - returns the flag byte of a DirEntry
//
//
//      Notes:
//
//-----------------------------------------------------------------------

typedef enum DIRENTRYOP
{
  DEOP_FIND = 0,
        DEOP_REMOVE = 1
} DIRENTRYOP;

class CDirectory
{
public:
    CDirectory(USHORT cbSector);
    ~CDirectory() {}

    VOID  Empty();


    SCODE  Init(CMStream *pmsParent, DIRINDEX cSect);


    SCODE  InitNew(CMStream *pmsParent);

    SCODE  FindGreaterEntry(
      DFSID sidChildRoot,
            CDfName const *pdfn,
            DFSID *psidResult);

    SCODE  SetStart(const DFSID sid, const SECT sect);
    SCODE  SetTime(const DFSID sid, WHICHTIME tt, TIME_T nt);
    SCODE  SetChild(const DFSID sid, const DFSID sidChild);
    SCODE  SetSize(const DFSID sid, const ULONG cbSize);
    SCODE  SetClassId(const DFSID sid, const GUID cls);
    SCODE  SetFlags(const DFSID sid, const MSENTRYFLAGS mse);
    SCODE  SetUserFlags(const DFSID sid,
                                DWORD dwUserFlags,
                                DWORD dwMask);

    inline SCODE  GetName(const DFSID sid, CDfName *pdfn);
    inline SCODE  GetStart(const DFSID sid, SECT * psect);
    inline SCODE  GetSize(const DFSID sid, ULONG *pulSize);

    SCODE  GetChild(const DFSID sid, DFSID *psid);
    inline SCODE  GetFlags(const DFSID sid, MSENTRYFLAGS *pmse);
    inline SCODE  GetClassId(const DFSID sid, GUID *pcls);
    inline SCODE  GetTime(const DFSID sid, WHICHTIME tt, TIME_T *ptime);
    inline SCODE  GetUserFlags(const DFSID sid, DWORD *pdwUserFlags);

    SCODE  GetDirEntry(
            const DFSID sid,
            const DWORD dwFlags,
            CDirEntry **ppde);

    void  ReleaseEntry(DFSID sid);

    SCODE  CreateEntry(
            DFSID sidParent,
            CDfName const *pdfn,
            MSENTRYFLAGS mef,
            DFSID *psidNew);

    SCODE  RenameEntry(
            DFSID const sidParent,
            CDfName const *pdfn,
            CDfName const *pdfnNew);

    inline SCODE  IsEntry(
            DFSID const sidParent,
            CDfName const *pdfn,
            SEntryBuffer *peb);

    SCODE  DestroyAllChildren(
      DFSID const sidParent);

    SCODE  DestroyChild(
      DFSID const sidParent,
            CDfName const *pdfn);

    SCODE  StatEntry(DFSID const sid, 
                             CDfName *pNextKey,
                             STATSTGW *pstatstg);

    inline SCODE  Flush();

    inline void  SetParent(CMStream * pmsParent);

private:

    CDirVector _dv;
    DIRINDEX _cdsTable;
    CMStream * _pmsParent;
    DIROFFSET _cdeEntries;

    DFSID _sidFirstFree;
    
    SCODE  Resize(DIRINDEX);
    inline DIRINDEX  SidToTable(DFSID sid) const;
    inline DFSID  PairToSid(
            DIRINDEX iTable,
            DIROFFSET iEntry) const;

    inline SCODE  SidToPair(
            DFSID sid,
            DIRINDEX* pipds,
            DIROFFSET* pide) const;


    SCODE  GetFree(DFSID * psid);

    SCODE  InsertEntry(
      DFSID sidParent,
            DFSID sidInsert,
            CDfName const *pdfnInsert);

    SCODE  FindEntry(
      DFSID sidParent,
            CDfName const *pdfnFind,
            DIRENTRYOP deop,
            SEntryBuffer *peb);

    static int  NameCompare(
      CDfName const *pdfn1,
            CDfName const *pdfn2);

    SCODE SplitEntry(
  CDfName const *pdfn,
        DFSID sidTree,
        DFSID sidGreat,
        DFSID sidGrand,
        DFSID sidParent,
        DFSID sidChild,
        DFSID *psid);

    SCODE RotateEntry(
  CDfName const *pdfn,
        DFSID sidTree,
        DFSID sidParent,
        DFSID *psid);

    SCODE  SetColorBlack(const DFSID sid);
#ifdef _MSC_VER
#pragma warning(disable:4512)
// since there is a const member, there should be no assignment operator
#endif // _MSC_VER
};
#ifdef _MSC_VER
#pragma warning(default:4512)
#endif // _MSC_VER

#endif //__DIR_HXX__
