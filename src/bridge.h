/* API C sederhana antara aplikasi Symbian dan inti mGBA */
#ifdef __cplusplus
extern "C" {
#endif
int br_open(const void* rom, int romSize, const void* sav, int savSize);
void br_close(void);
void br_frame(unsigned keys);
#define BR_RATE 16000
int br_audio(short* out, int max);   /* PCM16 mono */
const unsigned short* br_video(void);   /* RGB565, lebar baris 256 */
void br_frameskip(int n);
int br_state_size(void);
int br_state_save(void* buf);
int br_state_load(const void* buf);
int br_cheat_add(const char* line);
void br_cheat_enable(int on);
void br_cheat_clear(void);
int br_save_clone(void** data);
void br_free(void* p);
#ifdef __cplusplus
}
#endif
