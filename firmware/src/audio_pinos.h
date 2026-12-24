#pragma once
// audio_pinos.h — confere os pinos do I2S antes de ligar o driver. Puro, testado no PC.

namespace audiopinos {

/** GPIO que existe no ESP32-S3 e não é da flash (26-32), da PSRAM octal do N16R8 (33-37), do BOOT (0) nem do USB (19/20). */
inline bool utilizavel(int p) {
  if (p < 1 || p > 48) return false;
  if (p == 19 || p == 20) return false;
  if (p >= 22 && p <= 37) return false;  // 22-25 não existem; 26-37 são da flash e da PSRAM
  return true;
}

/** Devolve o primeiro pino ruim (inutilizável, repetido ou já usado por outra peça), ou -1. */
inline int conflito(const int* audio, int nAudio, const int* outros, int nOutros) {
  for (int i = 0; i < nAudio; i++) {
    if (!utilizavel(audio[i])) return audio[i] < 0 ? 0 : audio[i];
    for (int j = 0; j < i; j++) if (audio[j] == audio[i]) return audio[i];
    for (int j = 0; j < nOutros; j++) if (outros[j] == audio[i]) return audio[i];
  }
  return -1;
}

}  // namespace audiopinos
