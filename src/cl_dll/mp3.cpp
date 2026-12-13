// Temporary no-audio compatibility implementation for graphics-only builds.
// Preserves the client DLL's MP3 wrapper symbols and CMP3 object layout.
// Music and irrKlang-based 2D sound effects are intentionally disabled.

#include "hud.h"
#include "cl_util.h"
#include "mp3.h"

#include <string.h>

static CMP3 *g_pMP3_guess = NULL;

char *UTIL_VarArgs_guess(const char *format, ...);

CMP3::CMP3()
{
    VectorClear(m_vecUnknown08_guess);
    VectorClear(m_vecUnknown14_guess);
    VectorClear(m_vecUnknown20_guess);
}

void CMP3::Disabled_guess(void) {}
void CMP3::Frame(void) {}

int CMP3::Initialize(void)
{
    m_bInitialized_guess = true;
    m_pszPending_guess = NULL;
    m_pLocalPlayer_guess = NULL;
    m_iUnknown2C_guess = 0;
    m_iUnknown30_guess = 0;
    m_bUnknown34_guess = false;
    m_bUnknown35_guess = false;
    m_szMP3File[0] = 0;
    m_iIsPlaying = 0;
    m_iIsPaused_guess = 0;
    m_iVolume_guess = 0;
    m_bHold_guess = false;
    m_flFadeoutStart = 0;
    m_flFadeoutDuration = 0;
    m_flFadeinStart_guess = 0;
    m_flFadeinDuration_guess = 0;
    m_bLoop_guess = false;
    m_bStopping_guess = false;
    return 1;
}

int CMP3::PlayMP3(const char *pszSong)
{
    (void)pszSong;
    return 0;
}

int CMP3::PlayMP3Path_guess(const char *pszPath)
{
    (void)pszPath;
    return 0;
}

void CMP3::PlaySFX_guess(const char *pszSample, int iType, bool bFlag, Vector vecOrigin)
{
    (void)pszSample; (void)iType; (void)bFlag; (void)vecOrigin;
}

int CMP3::SetPaused_guess(bool bPaused)
{
    m_iIsPaused_guess = bPaused ? 1 : 0;
    return 1;
}

int CMP3::Shutdown(void)
{
    m_bInitialized_guess = false;
    return 1;
}

int CMP3::StopMP3(float fade)
{
    (void)fade;
    m_szMP3File[0] = 0;
    m_iIsPlaying = 0;
    m_bStopping_guess = false;
    return 1;
}

void IrrKlangCreate_guess(void)
{
    IrrKlangDestroy_guess();
    g_pMP3_guess = new CMP3;
    if (g_pMP3_guess)
        g_pMP3_guess->m_bInitialized_guess = false;
}

void IrrKlangDestroy_guess(void)
{
    delete g_pMP3_guess;
    g_pMP3_guess = NULL;
}

void IrrKlangFrame_guess(void)
{
    if (g_pMP3_guess && !g_pMP3_guess->m_bInitialized_guess)
        g_pMP3_guess->Initialize();
}

void IrrKlangInitialize_guess(void)
{
    if (g_pMP3_guess)
        g_pMP3_guess->Initialize();
}

bool IrrKlangIsPaused_guess(void)
{
    return g_pMP3_guess && g_pMP3_guess->m_iIsPaused_guess != 0;
}

void IrrKlangPlayMP3_guess(const char *pszFile)
{
    if (g_pMP3_guess)
        g_pMP3_guess->PlayMP3(pszFile);
}

void IrrKlangPlaySFX_guess(const char *pszFile, int iType, bool bFlag, vec3_t vecOrigin)
{
    (void)pszFile; (void)iType; (void)bFlag; (void)vecOrigin;
}

void IrrKlangSetFade_guess(float flParm1, float flParm2, float flParm3, float flParm4)
{
    if (!g_pMP3_guess) return;
    if (flParm1 >= 0) g_pMP3_guess->m_flFadeoutStart = flParm1;
    if (flParm2 >= 0) g_pMP3_guess->m_flFadeoutDuration = flParm2;
    if (flParm3 >= 0) g_pMP3_guess->m_flFadeinStart_guess = flParm3;
    if (flParm4 >= 0) g_pMP3_guess->m_flFadeinDuration_guess = flParm4;
}

void IrrKlangSetLoop_guess(bool bLoop)
{
    if (g_pMP3_guess) g_pMP3_guess->m_bLoop_guess = bLoop;
}

void IrrKlangSetPaused_guess(bool bPaused)
{
    if (g_pMP3_guess) g_pMP3_guess->SetPaused_guess(bPaused);
}

void IrrKlangSetStopping_guess(bool bStopping)
{
    if (g_pMP3_guess) g_pMP3_guess->m_bStopping_guess = bStopping;
}

void IrrKlangStop_guess(float flFadeTime)
{
    if (g_pMP3_guess) g_pMP3_guess->StopMP3(flFadeTime);
}

void __stdcall OutputAverage_guess(const unsigned char *pData, unsigned int iSize)
{
    unsigned int i;
    int total = 0;
    if (!pData || !iSize) return;
    for (i = 0; i < iSize; ++i) total += pData[i];
    gEngfuncs.pfnCenterPrint(UTIL_VarArgs_guess("%.3f\\n", (float)total / (float)iSize));
}
