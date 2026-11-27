#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "blis.h"

extern double contador_tiempo_empaquetado;
extern double contador_tiempo_empaquetado_2;
extern double contador_tiempo_kernel;
void speed_benchmark(){
    char * filename = "blis_performance_results_2X2_no_store.csv";
    FILE* csv_file = fopen(filename, "w");
    if (csv_file == NULL) {
        fprintf(stderr, "Error: Could not open file %s for writing.\n", filename);
        exit(1);
    }
  
    cntx_t* cntx = bli_gks_query_cntx();
    obj_t a, b, c;
    obj_t alpha, beta;
    num_t dt = BLIS_FLOAT;
   
    bli_obj_create(dt, 1, 1, 0, 0, &alpha);
    bli_obj_create(dt, 1, 1, 0, 0, &beta);

    // Set up scalar multipliers (alpha = 1.0, beta = 0.0)
    bli_setsc(2.0f, 0.0, &alpha); 
    bli_setsc(1.2f, 0.0, &beta);  

    // Print CSV Header to stdout
    fprintf(csv_file, "M,NC,MC,KC,Time_Sec,GFLOPS\n");
    fflush(csv_file);
    // Define the parameter ranges for the sweep
    dim_t m_start = 128, m_end = 8192,  m_step = 128;
    dim_t kc_start = 32,  kc_end = 2048,   kc_step = 32;
    dim_t mc_start = 32,  mc_end = 768,  mc_step = 32;
    dim_t nc_start = 8192,  nc_end = 8192,  nc_step = 1024, nc=8192;

    //printf("Done init. Proceed with loop...\n");
    // Nested parametric sweep loops
    for(dim_t m = m_start; m <= m_end; m *= 2 ){
    //for (dim_t nc = nc_start; nc <= nc_end; nc += nc_step) {
        for (dim_t kc = kc_start; kc <= kc_end && kc <= m; kc += kc_step) {
            for (dim_t mc = mc_start; mc <= mc_end && mc <= m; mc += mc_step) {
            
                bli_obj_create(BLIS_HALF, m, m, 0, 0, &a);
                bli_obj_create(BLIS_HALF, m, m, 0, 0, &b);
                bli_obj_create(dt, m, m, 0, 0, &c);
                // Re-randomize / clear data matrices between runs
                bli_randm(&a);
                bli_randm(&b);
                bli_setm(&BLIS_ZERO, &c);
                
		        blksz_t my_kc;
                blksz_t my_mc;
                blksz_t my_nc;
                
		        bli_blksz_init_easy( &my_mc, mc, mc, mc, mc, mc, mc );
                bli_blksz_init_easy( &my_kc, kc, kc, kc, kc, kc, kc );
                bli_blksz_init_easy( &my_nc, nc, nc, nc, nc, nc, nc );

                bli_cntx_set_blksz( BLIS_NC, &my_nc, 0, cntx );
                bli_cntx_set_blksz( BLIS_MC, &my_mc, 0, cntx );
		        bli_cntx_set_blksz( BLIS_KC, &my_kc, 0, cntx );

                // Benchmark the specific execution window
    		    bli_obj_set_comp_prec( BLIS_HALF_PREC, &c );
                double start_time = bli_clock();
                bli_gemm_ex(&alpha, &a, &b, &beta, &c, cntx, NULL);
                double end_time = bli_clock();
                
                double total_flops = 2.0 * (double)m * (double)m * (double)m;
                double elapsed_time = end_time - start_time;
                double gflops = total_flops / (elapsed_time * 1.0e9);

                // Write metrics to the CSV file descriptor instead of stdout
                fprintf(csv_file, "%ld,%ld,%ld,%ld,%.6f,%.2f\n", 
                        m,(long)nc,(long)mc, (long)kc, elapsed_time, gflops);
                //fprintf(stdout, "%ld,%ld,%ld,%ld,%.6f,%.2f\n", 
                //        m,(long)nc,(long)mc, (long)kc, elapsed_time, gflops);

                //fflush(stdout);
                
                // Force flush ensures that data isn't lost if the process hangs/crashes
                fflush(csv_file);
                bli_obj_free(&a);
                bli_obj_free(&b);
                bli_obj_free(&c);
            }
            //printf("Completed %.1f %%\n",(100.0*m)/(100.0*m_end));
            //printf("\n");
        }
    }
    // Safely close the file stream
    fclose(csv_file);
    
//}
}
void test(){
    obj_t a, b, c; 
    obj_t alpha, beta;
    num_t dt = BLIS_FLOAT; // Using 32-bit float

    bli_obj_create( dt, 1, 1, 0, 0, &alpha );
	bli_obj_create( dt, 1, 1, 0, 0, &beta );

    // 2. Initialize inputs identically (Alpha = 1.0, Beta = 0.0)
    bli_setsc(1.0f, 0.0, &alpha); 
    bli_setsc(0.0f, 0.0, &beta);
    
    
    
    FILE* csv_file = fopen("res.csv", "w");
    fprintf(csv_file,"VPACK,REGULAR,GEMM,M,N,K\n");fflush(csv_file);
    for(int j = 8 ; j<=2056 ; j+=64){
        for(int i = 8 ; i<=2056 ; i+=64){
            contador_tiempo_empaquetado=0.0;
            contador_tiempo_empaquetado_2=0.0;
            contador_tiempo_kernel=0.0;



            // 1. Create BLIS objects
            bli_obj_create(BLIS_HALF, i, j, 0, 0, &a);
            bli_obj_create(BLIS_HALF, j, i, 0, 0, &b);
            bli_obj_create(dt, i, i, 0, 0, &c);
            bli_randm(&a);
            bli_randm(&b);
            bli_setm(&BLIS_ZERO, &c);

            bli_obj_set_comp_prec( BLIS_HALF_PREC, &c);
            bli_gemm(&alpha, &a, &b, &beta, &c);

            bli_obj_free(&a); bli_obj_free(&b);bli_obj_free(&c);
            

            fprintf(csv_file,"%lf,%lf,%lf,%d,%d,%d\n",contador_tiempo_empaquetado_2, contador_tiempo_empaquetado, contador_tiempo_kernel,j,j,i);
            fflush(csv_file);

        }
    }
    bli_obj_free(&alpha); 
    bli_obj_free(&beta);
    fclose(csv_file);
}
int main() {
    bli_init();

    speed_benchmark();
    bli_finalize();
    return 0;
}
