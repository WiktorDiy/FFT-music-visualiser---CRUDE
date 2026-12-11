#define MINIAUDIO_IMPLEMENTATION
#include "libs\miniaudio-master\miniaudio.h"
#include <stdio.h>
#include "fft.h"
#include "libs\g_class.h"
#include <math.h>
#include <cstdint>
#include <thread>
#include <conio.h>
#include <string>
#include <windows.h>
fft_stuff F;


    ma_result result;
    ma_decoder decoder;
    ma_device_config deviceConfig;
    ma_device device;
    ma_decoder_config decoderConfig; 




static float gain = 1.07f;         
float dt = 1.0f/100.0f;                
float error;

float P = 0.0;
float I_H = 1.0;
float I_L = 1.2;
float I = 0.4;
float D = 2.0;                      
float TARGET = 0.90;
float proportional, derivative;
float previous, integral;

   

float PID;
float pid_result_history[1024];
float prop[1024], integr[1024], diriv[1024];
float prop_n[1024], integr_n[1024], diriv_n[1024];
float pid_result[1024];
float max[1024];
float result_n[1024];
float max_n[1024];

float gain_offset = 1.5f;
float q = 0, w = 0, e = 0;

void reset_qwe_timer() {
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        q = 0;
        w = 0;
        e = 0;
    }
}
void pid(){
        //   q = 0;
        // w = 0;
        // e = 0;
      float peak = 0;
    for(int i = 0; i<FFT_SIZE/2; i++){
        if(peak < F.normalised_out[i]) peak = F.normalised_out[i];
    }

    error = TARGET - peak * gain;

    if (fabsf(error) < 0.045f) error = 0.0f;

    proportional = error;

    bool moving_up = (error > 0);
    bool is_overshot = (peak * gain > TARGET);
    if (peak > 1e-3f && !(moving_up && is_overshot)) {
        if(moving_up){
             integral += (error * dt * I_H);
        } else {
             integral += (error * dt * I_L);
        }
    }
    
    derivative = (error - previous) / dt;
    previous = error;

   
    float p_term = P * proportional;

    
    float d_term = 0.0f;
    
    if ((error < 0.0f && derivative < 0.0f) ) {
        d_term = D * derivative;
    }

    PID = p_term + I * integral + d_term;

    
    float target_gain = gain + PID * dt * 40.0f;

    
    gain = (gain * 0.90f) + (target_gain * 0.10f);

    
    if (gain > 32.0f) gain = 32.0f;
    if (gain < 0.25f) gain = 0.25f;

    
    float max_amp_after_gain = 0;
    for(int i = 0; i<FFT_SIZE/2; i++){
        F.normalised_out[i] *= gain;
        if(max_amp_after_gain < F.normalised_out[i]) max_amp_after_gain = F.normalised_out[i];
    }


    for(int i = 1023; i > 0; i--){
        pid_result_history[i] = pid_result_history[i-1];
        prop[i] = prop[i-1];
        integr[i] = integr[i-1];
        diriv[i] = diriv[i-1];
        pid_result[i] = pid_result[i-1];
        max[i]    = max[i-1];
    }
    pid_result[0] = gain;
    max[0]    = peak;
    prop[0] = p_term;
    integr[0] = I*integral;
    diriv[0] = D*derivative/10;
    pid_result_history[0] = max_amp_after_gain;

    

    for(int i = 0; i<1024; i++){
        //if(e<prop[i])e = prop[i];
        if(e<integr[i])e = integr[i]*2;
        //if(e<diriv[i]/10)e = diriv[i];
        if(q<pid_result[i])q = pid_result[i];
        if(w<max[i])w = max[i];
    }
    for(int i = 0; i<1024; i++){
        prop_n[i] = prop[i]/e;
        integr_n[i]= integr[i]/e;
        diriv_n[i]= diriv[i]/e;
       pid_result[i] = pid_result[i]/q;
       max_n[i] = max[i]/w;
    }
    

    
  
    

    //printf("%f \n", gain);
    
    
}
void do_fft(){
    F.assemble_buffor();
    F.apply_hann();
    F.fft();
    F.uncomplex_result();
    F.normalise_result();
   
    pid();
    F.smoothify();
    F.bandify();
    F.peakify();
}

#ifdef FILE
void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
    ma_decoder* pDecoder = (ma_decoder*)pDevice->pUserData;
    if (pDecoder == NULL) {
        return;
    }
   
    ma_decoder_read_pcm_frames(pDecoder, pOutput, frameCount, NULL);
    float* samples = (float*)pOutput;              
    ma_uint32 channels = pDecoder->outputChannels;

   
    for (ma_uint32 i = 0; i < frameCount; i++) {
        float sample = samples[i * channels];      
        F.push_sample(sample);
    }
    //printf("%f \n", samples[0]);
    
    do_fft();
    


    (void)pInput;
}
#else

void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
    // pOutput is NULL in loopback mode; read system audio from pInput instead
    const float* samples = (const float*)pInput;
    ma_uint32 channels = pDevice->capture.channels; // Use capture channels for loopback

    for (ma_uint32 i = 0; i < frameCount; i++) {
        float sample = samples[i * channels]; // Take the first channel (mono)
        F.push_sample(sample);
    }

    do_fft();

    (void)pOutput; // Unused
}

#endif


std::string song = "dota";

void drawText(float x, float y, const char *string, void *font) {
    glRasterPos2f(x, y); 
    int len = (int)strlen(string);
    for (int i = 0; i < len; i++) {
        glutBitmapCharacter(font, string[i]); 
    }
}
void print_gain(){
    glColor3f(1.0f, 1.0f, 1.0f); 
    char text[64];         
    text[0] = 'G';
    text[1] = 'A';
    text[2] = 'I';
    text[3] = 'N';
    text[4] = ':';
    text[5] = ' ';
     
        snprintf(text+6, sizeof(text), "%.4f", gain);
        drawText(0.7, 0.7, text, GLUT_BITMAP_HELVETICA_18);
}
void print_PID(){
    float dim = 0.5f;
     glPointSize(3.0f); 
    glBegin(GL_POINTS);

        // --- RED POINTS ---
        glColor3f(1.0f*dim, 0.0f*dim, 0.0f*dim); 
        for (int i = 0; i < 1024; i++) {
            
            float x = -1.0f + (2.0f * i / 1024.0f);
            float y =  integr_n[i]; // Top section
            glVertex2f(x, y); 
        }

        // --- BLUE POINTS ---
        glColor3f(0.0f*dim, 0.0f*dim, 1.0f*dim); 
        for (int i = 0; i < 1024; i++) {
            float x = -1.0f + (2.0f * i / 1024.0f);
            float y =  prop_n[i]; // Middle section
            glVertex2f(x, y); 
        }

        // --- GREEN POINTS ---
        glColor3f(0.0f*dim, 1.0f*dim, 0.0f*dim); 
        for (int i = 0; i < 1024; i++) {
            float x = -1.0f + (2.0f * i / 1024.0f);
            float y = pid_result_history[i]/4; // Bottom section
            glVertex2f(x, y); 
        }
        glPointSize(1.0f); 
        // --- ORANGE POINTS ---
        glColor3f(1.0f*dim, 0.5f*dim, 0.0f*dim); 
        for (int i = 0; i < 1024; i++) {
            float x = -1.0f + (2.0f * i / 1024.0f);
            float y = diriv_n[i]; // Bottom section
            glVertex2f(x, y); 
        }
        glPointSize(3.0f); 
        // --- PURPLR POINTS ---
        glColor3f(1.0f*dim, 0.0f*dim, 1.0f*dim); 
        for (int i = 0; i < 1024; i++) {
            float x = -1.0f + (2.0f * i / 1024.0f);
            float y = max[i]; // Bottom section
            glVertex2f(x, y); 
        }


    glEnd();
}



void draw() {
    

    glClear(GL_COLOR_BUFFER_BIT);
    
    glLineWidth(7.0f);

    print_gain();
    print_PID();
    


   
        glColor3f(0.2f, 0.4f, 1.0f);
     const int m = 64;
 

    glBegin(GL_LINES);
    for (int i = 0; i < m; i++) {
      

        glVertex2f(-1.0f+2*(float)i/float(m-1), -1.0f);    
        glVertex2f(-1.0f+2*(float)i/float(m-1), -1.0f+2.0f*F.bands_64[i]*gain_offset);       
    }

    glEnd();

    glBegin(GL_LINES);
    for (int i = 0; i < m; i++) {
      
          glColor3f(0.7f, 0.0f, 1.0f);
        if(F.peaks[i] != 0){
             glVertex2f(-1.0f+2*(float)i/float(m-1), -1.0f+2*F.peaks[i]*gain_offset);     
        glVertex2f(-1.0f+2*(float)i/float(m-1), -1.0f+2.0f*F.peaks[i]*gain_offset+0.01);         
        }
       
    }

    glEnd();
    glFlush();
}

void key_special(int key, int x, int y) {
    if (key == GLUT_KEY_F11) {
        static bool is_fullscreen = false;
        if (!is_fullscreen) {
            glutFullScreen();
            is_fullscreen = true;
        } else {
            glutReshapeWindow(1024, 600);
            glutPositionWindow(80, 80);
            is_fullscreen = false;
        }
    }
}
void graphics_init(){
    G g = G(1024,600, 120, "tittle", draw, key_special);
}
int main(void)
{
    std::thread graphics_thread(graphics_init);
      std::thread timer_thread(reset_qwe_timer);
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);

    
    F.init();


#ifdef FILE
    decoderConfig = ma_decoder_config_init(ma_format_f32, 0, 0);
    std::string path = "src\\wav\\" + song + ".wav";
    result = ma_decoder_init_file(path.c_str(), &decoderConfig, &decoder);
    if (result != MA_SUCCESS) {
        return -2;
    }
    g:

    
    deviceConfig = ma_device_config_init(ma_device_type_playback);
    deviceConfig.playback.format   = decoder.outputFormat;
    deviceConfig.playback.channels = decoder.outputChannels;
    deviceConfig.sampleRate        = decoder.outputSampleRate;
    printf("%d \n", decoder.outputSampleRate);
    deviceConfig.dataCallback      = data_callback;
    deviceConfig.pUserData         = &decoder; // Pass the decoder to the callback.

    if (ma_device_init(NULL, &deviceConfig, &device) != MA_SUCCESS) {
        printf("Failed to open playback device.\n");
        ma_decoder_uninit(&decoder);
        return -3;
    }
#else
    deviceConfig = ma_device_config_init(ma_device_type_loopback);
    deviceConfig.capture.pDeviceID = NULL; // Use default playback device
    deviceConfig.capture.format    = ma_format_f32;
    deviceConfig.capture.channels  = 2;    // Usually 2 for system audio; adjust if needed
    deviceConfig.sampleRate        = 44100; // Or 48000, matching your system
    deviceConfig.dataCallback      = data_callback;
    deviceConfig.pUserData         = NULL; // No decoder needed

    // Force WASAPI backend for loopback support
    ma_backend backends[] = { ma_backend_wasapi };
    if (ma_device_init_ex(backends, 1, NULL, &deviceConfig, &device) != MA_SUCCESS) {
        printf("Failed to initialize loopback device.\n");
        return -3;
    }

#endif

   
    if (ma_device_start(&device) != MA_SUCCESS) {
        printf("Failed to start playback device.\n");
        ma_device_uninit(&device);
        ma_decoder_uninit(&decoder);
        return -4;
    }
    while(true){
        if(getchar() == 'q')break; 
    }
  

    ma_device_uninit(&device);
    ma_decoder_uninit(&decoder);
    graphics_thread.detach();
    timer_thread.detach();
    SetThreadExecutionState(ES_CONTINUOUS);
    return 0;
}