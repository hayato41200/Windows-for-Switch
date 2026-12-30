/* PC test of Drivers/SdMmcDxe/SettingsFile.c on SD images. Run run.sh (Linux). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../Drivers/SdMmcDxe/SettingsFile.h"

static UINT8  *mImage;
static UINT64 mSectors, mWrote;
static int    mWrites, mFailWrite, mTear;

static BOOLEAN Rd (void *C, UINT64 Lba, UINT8 *B) { assert (Lba < mSectors); memcpy (B, mImage + Lba * 512, 512); return TRUE; }
static BOOLEAN Wr (void *C, UINT64 Lba, CONST UINT8 *B)
{
  assert (Lba < mSectors);
  mWrites++; mWrote = Lba;
  if (mFailWrite) return FALSE;
  memcpy (mImage + Lba * 512, B, mTear ? 100 : 512);
  return !mTear;
}

int main (int argc, char **argv)
{
  SF_DISK  D = { Rd, Wr, NULL, 0 };
  UINT8    In[32] = { 0 }, Out[32], *Before;
  FILE     *F = fopen (argv[2], "rb");
  int      K;
  UINT64   S, First, Second;

  fseek (F, 0, SEEK_END); mSectors = D.Sectors = ftell (F) / 512; rewind (F);
  mImage = malloc (mSectors * 512); assert (fread (mImage, 512, mSectors, F) == mSectors); fclose (F);

  if (!strcmp (argv[1], "none") || !strcmp (argv[1], "damaged")) {          /* no usable file: nothing may be written */
    SF_RESULT Want = argv[1][0] == 'n' ? SfNoFile : SfDamaged;
    assert (SettingsFileLoad (&D, Out) == Want);
    assert (SettingsFileSave (&D, In) == Want && mWrites == 0);
  } else if (!strcmp (argv[1], "ok")) {
    assert (SettingsFileLoad (&D, Out) == SfOk && !memcmp (Out, In, 32));
    Before = malloc (mSectors * 512); memcpy (Before, mImage, mSectors * 512);
    First = Second = 0;
    for (K = 1; K <= 200; K++) {
      In[0] = (UINT8)K; In[31] = (UINT8)(K * 7);
      assert (SettingsFileSave (&D, In) == SfOk && mWrites == K);
      if (K == 1) First = mWrote; else if (K == 2) Second = mWrote;
      assert (mWrote == ((K & 1) ? First : Second));
      assert (SettingsFileLoad (&D, Out) == SfOk && !memcmp (Out, In, 32));
    }
    assert ((First > Second ? First - Second : Second - First) == 4);
    assert (SettingsFileSave (&D, In) == SfOk && mWrites == 200);           /* the same settings: no write */
    for (S = 0; S < mSectors; S++) assert (S == First || S == Second || !memcmp (Before + S * 512, mImage + S * 512, 512));
    /* a failed and a torn write keep the last settings */
    memcpy (Out, In, 32); In[1] = 9;
    mFailWrite = 1; assert (SettingsFileSave (&D, In) == SfIoError); mFailWrite = 0;
    assert (SettingsFileLoad (&D, In) == SfOk && !memcmp (Out, In, 32));
    In[1] = 9; mTear = 1; assert (SettingsFileSave (&D, In) == SfIoError); mTear = 0;
    assert (SettingsFileLoad (&D, In) == SfOk && !memcmp (Out, In, 32));
    In[1] = 9; assert (SettingsFileSave (&D, In) == SfOk && SettingsFileLoad (&D, Out) == SfOk && Out[1] == 9);
    if (argc > 3) { F = fopen (argv[3], "wb"); fwrite (mImage, 512, mSectors, F); fclose (F); }
  } else if (!strcmp (argv[1], "newer2")) {
    assert (SettingsFileLoad (&D, Out) == SfOk && Out[0] == 2);
  } else {                                                                  /* fuzz: broken structures must neither crash nor write elsewhere */
    int Ok = 0, Seed;
    UINT64 Area = argc > 3 ? strtoull (argv[3], 0, 0) : mSectors;
    Before = malloc (mSectors * 512); memcpy (Before, mImage, mSectors * 512);
    static const UINT64 Hot[] = { 0, 1, 2, 2048 };
    for (Seed = 1; Seed <= 200000; Seed++) {
      UINT64 At[4]; int N = 1 + rand () % 4;
      srand (Seed);
      for (K = 0; K < N; K++) {
        At[K] = (rand () % 5 ? Hot[rand () % 4] : 2048 + rand () % Area) * 512 + rand () % (rand () % 2 ? 96 : 512);
        mImage[At[K]] = (UINT8)rand ();
      }
      mWrites = 0; In[2] = (UINT8)Seed;
      SettingsFileLoad (&D, Out);
      if (SettingsFileSave (&D, In) == SfOk) Ok++;
      if (mWrites) {
        assert (mWrites == 1 && !memcmp (Before + mWrote * 512, "SWOA-UEFI-CFG-1", 16));
        memcpy (mImage + mWrote * 512, Before + mWrote * 512, 512);
      }
      for (K = 0; K < N; K++) mImage[At[K]] = Before[At[K]];
    }
    printf ("  fuzz: %d of 200000 still saved\n", Ok);
  }
  printf ("  %s %s: OK\n", argv[1], argv[2]);
  return 0;
}
