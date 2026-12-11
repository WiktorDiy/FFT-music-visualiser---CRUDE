
#ifndef FFT
#define FFT
#include <complex>
#include <math.h>
#include<cstring>
#define FFT_SIZE (1<<13)

#include <atomic>
struct fft_stuff{
    std::atomic<bool> av = false;
    float internal_sample_buff[FFT_SIZE];
    float fft_in[FFT_SIZE];
    
    float hann_precalc[FFT_SIZE];
    std::complex<float> fft_out[FFT_SIZE];
    float real_out[FFT_SIZE/2];
    float normalised_out[FFT_SIZE/2];
    float smooth[FFT_SIZE/2];
    float bands_64[64];
    float peaks[64];
    float peaks_hold[64];
    
    size_t circ_index = 0;  
    float pi = atan2f(1,1)*4;
    void init(){
        for(size_t i = 0; i<FFT_SIZE; i++){
            hann_precalc[i] = 0.5-0.5*cosf(2*pi*i/(FFT_SIZE-1));
        }
    }
    inline void push_sample(float sample){
        if(circ_index>=FFT_SIZE) circ_index = 0;
        internal_sample_buff[circ_index++] = sample;
    }
    inline void assemble_buffor(){
        for (size_t i = 0; i < FFT_SIZE; i++)
            fft_in[i] = internal_sample_buff[(circ_index + i) % FFT_SIZE];
    }
    inline void apply_hann(){
        for(size_t i = 0; i<FFT_SIZE; i++){
            fft_in[i] *= hann_precalc[i];
        }
    }

    void fft_r(float in[], size_t deph, std::complex<float> out[], size_t n){
    if(1 == n){
        out[0] = in[0];
        return;
    }
    fft_r(in, deph*2, out, n/2);
    fft_r(in+deph, deph*2, out+n/2, n/2);

    for(size_t k = 0; k<n/2; k++){
        float t = (float)k/n;
        std::complex<float> v = std::polar(1.0f, -2.0f * pi * t)*out[k+n/2];
        std::complex<float> e = out[k];
        out[k] = e+v;
        out[k+n/2] = e-v;
    }
}


    void fft(){
        fft_r(fft_in, 1, fft_out, FFT_SIZE);
    }

    inline void uncomplex_result(){
        for(size_t i = 0; i<FFT_SIZE/2; i++){
            real_out[i] = hypotf(std::real(fft_out[i+1]), std::imag(fft_out[i+1]))*2;
        }
        real_out[FFT_SIZE/2-1] /= 2;
    }
    inline void normalise_result(){
    
        

    

    // Fixed single-sided amplitude scale: a unit-amplitude sine at a bin
    // center yields 1.0. Input amplitude is preserved (a 0.5 sine -> 0.5).
    constexpr float kAmplitudeScale = 2.3f / FFT_SIZE;

    for (size_t i = 0; i < FFT_SIZE/2; i++) {
        normalised_out[i] = real_out[i] * kAmplitudeScale;
    }

    // Nyquist bin must not be doubled (2/N -> 1/N).
    normalised_out[FFT_SIZE/2 - 1] = real_out[FFT_SIZE/2 - 1] * 0.5f;
    }


    
        

    void smoothify(){
        for(int i = 0; i<FFT_SIZE/2; i++){
         smooth[i] += (float)(normalised_out[i]-smooth[i])/9;
         //printf("%f \n", normalised_out[i]);
        }
    }
    void herabeRange(int& low, int& high, int arr_size, int samplerate)
    {
        double hz_per_bin = (double)samplerate / arr_size;

        low  = (int)(20    / hz_per_bin);   // bin for 20 Hz
        high = (int)(20000 / hz_per_bin);   // bin for 20 kHz

        if (high > arr_size/2 - 1) high = arr_size/2 - 1;   // stay in array
    }
    inline int map_to_musical_index(float normalised_val,
                                    int fft_size,          // FULL FFT size (not /2)
                                    int samplerate,
                                    int& last_index)
    {
        static const float kCenter[64] = {
            // 1-16  Sub-Bass & Bass
            21.1f,  23.5f,  26.2f,  29.2f,  32.5f,  36.2f,  40.3f,  44.9f,
            50.1f,  55.8f,  62.1f,  69.2f,  77.1f,  85.9f,  95.7f, 106.6f,
            // 17-32 Low-Mid & Midrange
            118.7f, 132.2f, 147.3f, 164.1f, 182.8f, 203.6f, 226.8f, 252.7f,
            281.5f, 313.6f, 349.3f, 389.1f, 433.5f, 482.9f, 537.9f, 599.2f,
            // 33-48 Upper-Mid & Presence
            667.5f, 743.6f, 828.4f, 922.8f, 1030.0f, 1150.0f, 1280.0f, 1420.0f,
            1580.0f, 1760.0f, 1960.0f, 2190.0f, 2440.0f, 2720.0f, 3020.0f, 3370.0f,
            // 49-64 Treble & Brilliance
            3750.0f, 4180.0f, 4660.0f, 5190.0f, 5780.0f, 6440.0f, 7170.0f, 7990.0f,
            8900.0f, 9920.0f, 11050.0f, 12310.0f, 13710.0f, 15270.0f, 17010.0f, 18950.0f
        };
        static const float kEdge[65] = {
            20.0f,  22.3f,  24.8f,  27.6f,  30.8f,  34.3f,  38.2f,  42.6f,
            47.4f,  52.8f,  58.9f,  65.6f,  73.0f,  81.4f,  90.6f, 101.0f, 112.5f,
            125.3f, 139.6f, 155.5f, 173.2f, 192.9f, 214.9f, 239.4f, 266.7f, 297.1f,
            331.0f, 368.7f, 410.7f, 457.5f, 509.7f, 567.7f, 632.5f, 704.5f, 784.8f,
            874.3f, 973.9f, 1080.0f,1210.0f,1350.0f,1500.0f,1670.0f,1860.0f,2070.0f,
            2310.0f,2570.0f,2870.0f,3190.0f,3560.0f,3960.0f,4410.0f,4920.0f,5480.0f,
            6100.0f,6800.0f,7570.0f,8430.0f,9400.0f,10470.0f,11660.0f,12990.0f,
            14470.0f,16120.0f,17950.0f,20000.0f
        };

        if (fft_size < 2 || samplerate <= 0) return 0;

        const int max_bin = fft_size / 2 - 1;
        const double hz_per_bin = (double)samplerate / fft_size;

        // clamp x
        if (normalised_val <= 0.0f) normalised_val = 0.0f;
        if (normalised_val >= 1.0f) normalised_val = 1.0f;

        // x → band index 0..63 (nearest band)
        int band = (int)lroundf(normalised_val * 63.0f);
        if (band < 0)  band = 0;
        if (band > 63) band = 63;

        // band center Hz → FFT bin
        int index = (int)lroundf(kCenter[band] / hz_per_bin);
        if (index < 0)       index = 0;
        if (index > max_bin) index = max_bin;

        // enforce strictly increasing
        if (index <= last_index) index = last_index + 1;
        if (index > max_bin)     index = max_bin;
        last_index = index;

        return index;
    }
inline float logy(float linear){
    // linear in [0, 1]  ->  logarithmic in [0, 1]
    if (linear <= 0.0f) return 0.0f;          // log(0) = -inf; clamp
    const float k = 45.0f;                    // dynamic range, in decades
    return log10f(1.0f + (k - 1.0f) * linear) / log10f(k);
}
    void bandify(){
             int start, end;
            herabeRange(start, end, FFT_SIZE, 48000);
            int li = -1;
            for(int i = 0; i<64; i++){
                float x = (float)i / (float)(64 - 1);
                int bin = start + map_to_musical_index(x, FFT_SIZE, 48000, li);
                //int range = (int)(log10f((float)(bin + 1)) * 1.5f); 
               



                        // ---- positional gain: rise with band index ----
                const float GAIN_MIN  = 1.0f;    // gain at band 0
                const float GAIN_MAX  = 20.0f;   // gain at band 63
                const float CURVE     = 1.55f;    // >1 = slow rise then steep; <1 = steep then flat

               
                    float t = (float)i / 63.0f;                     // 0..1
                    float shaped = powf(t, CURVE);                  // curve the ramp
                    float gain = GAIN_MIN + (GAIN_MAX - GAIN_MIN) * shaped;


                    bands_64[i] = logy(smooth[bin] * (gain*0.05));


            }



            
    }

    void peakify(){
        float peak_time = 0.2;
        for(int i = 0; i<64; i++){
            if(peaks_hold[i]>0){
               peaks_hold[i] -= 0.01;
            }else{
                float t = peaks[i];   // 1 at top, 0 at bottom
                float decay = 0.0006f + 0.0045f * t + 0.00005f * t * t;
                peaks[i] -= decay;
            }
           
            
            if (peaks[i] < 0.0f) peaks[i] = 0.0f;
            if(peaks[i]<bands_64[i]){
                peaks[i] = bands_64[i];
                peaks_hold[i] = peak_time;
            }

        }
    }
    void reset() {
        std::memset(fft_out,  0, sizeof(fft_out));
        std::memset(real_out, 0, sizeof(real_out));

    }
};














#endif