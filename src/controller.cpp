#include "../includes/time_functions.h"
#include "../includes/common_functions.h"
#include "../includes/device_functions.h"

using namespace LibSerial;

#define MAX_LIGHT 60 //55

#define CURRENT_RAMP_TEST 1 //0 for normal exp and 1 for current ramp test
#define TOTAL_RAMP_TEST_DURATION 60 // 60
#define RAMP_DURATION 50 // 1 for step, 50 for ramp (for 60 total, this is 5s stable at start and end)
#define MAX_TEST_CURRENT -0.5

struct option main_opts[] = {
	{"experiment_type", required_argument, NULL, 'E'},
	{"frequency", required_argument, NULL, 'f'},
	{"time", required_argument, NULL, 't'},
	{"current", required_argument, NULL, 'c'},
	{"stimulation_type", required_argument, NULL, 'S'},
	{"pulse_duration", required_argument, NULL, 'D'},
	{"lower_threshold_lp", required_argument, NULL, 'L'},
	{"upper_threshold_lp", required_argument, NULL, 'U'},
	{"lower_threshold_pd", required_argument, NULL, 'l'},
	{"upper_threshold_pd", required_argument, NULL, 'u'},
	{"input_channels", required_argument, NULL, 'i'},
	{"output_channels", required_argument, NULL, 'o'},
	{"serial_port", required_argument, NULL, 'P'},
	{"output_factor", required_argument, NULL, 'O'},
	{"photodiode_threshold", required_argument, NULL, 'p'},
	{"current_factor", required_argument, NULL, 'F'},
	{"light_gain", required_argument, NULL, 'g'},
	{"help", no_argument, NULL, 'h'},
	{0},
};

void do_print_usage ()
{
	printf("usage:\tcontroller [OPTS]\n");
	printf("\tOPTS:\t -E, --experiment_type: 0 for single neuron, 1 for invariant\n");
	printf("\t\t -f, --frequency: sample frequency (in Hz)\n");
	printf("\t\t -t, --time: experiment duration (in s)\n");
	printf("\t\t -L, --lower_threshold: lower threshold for burst detection (percentage)\n");
	printf("\t\t -U, --upper_threshold: upper threshold for burst detection (percentage)\n");
	printf("\t\t -c, --current: value of the current to inject (in nA)\n");
	printf("\t\t -S, --stimulation_type: 0 for continuous current, 1 for fixed pulses, 2 for variable pulses\n");
	printf("\t\t -D, --pulse_duration: if using stimulation by pulses, duration of the pulses (in s)\n");
	printf("\t\t -i, --input_channels: input channels, separated by commas (ej: 0,2,3,7)\n");
	printf("\t\t -o, --output_channels: output channels, separated by commas (ej: 0,2,3,7)\n");
	printf("\t\t -p, --serial_port: serial port\n");
	printf("\t\t -O, --output_factor: output factor\n");
	printf("\t\t -F, --current_factor: current factor\n");
	printf("\t\t -l, --light_threshold: light threshold\n");
	printf("\t\t -g, --light_gain: light gain, 0 or less is digital, greater than 0 is the actual value for analog\n");
	printf("\t\t -h, --help: print this help\n");
}

void parse_channels (char * str, int ** channels, int * n_chan) {
	int n_chan_aux = 0;
	int chan_aux[32];
	char * token = NULL;
	int i;

	token = strtok(str, ",");
	

	while (token != NULL) {
		chan_aux[n_chan_aux] = atoi(token);
		n_chan_aux++;

		token = strtok(NULL, ",");
	}

	*channels = (int *) malloc (sizeof(int) * n_chan_aux);
	*n_chan = n_chan_aux;

	for (i = 0; i < n_chan_aux; i++) {
		(*channels)[i] = chan_aux[i];
	}

	return;
}





int main (int argc, char *argv[]) {
	Params * params;
	SerialStream serial_stream;

	// DAQ variables
	void * dsc = NULL;
	Daq_session * session = NULL;
	double * input_values = NULL;
	double * output_values = NULL;

	// Time variables
	struct timespec ts_target, ts_start, ts_iter, ts_result;
	double t_elapsed; /* In microseconds */

	// General variables
	int i;

	char next_char = '0';
	int drift_counter = 0;

	char serial_port_name[30];
	memset(serial_port_name, '\0', sizeof(serial_port_name));
	strcpy(serial_port_name, "/dev/ttyUSB0");


	int experiment_type = 1; // default Invariants
	int stimulation_type = 0;
	int freq = 10000;
	int period;
	int duration = 120;
	int observation_time = 10;
	double max_current = 0.0;
	double th_lo_per_lp = 0.1;
	double th_up_per_lp = 0.7;
	double th_lo_per_pd = 0.1;
	double th_up_per_pd = 0.7;
	double output_factor = 1;
	float current_factor = 1;

	int n_out_chan = 0;
	int n_in_chan = 0;
	int * out_channels = NULL;
	int * in_channels = NULL;

	int pulse_duration = 1;
	double target_current = 0.0;

	int light_threshold = 20; // parameter for photodiode 
	double light_gain = 0; // light gain factor for direct conversion to current

	int light_value;
	int ret;

	while ((ret = getopt_long(argc, argv, "E:f:t:L:U:l:u:c:S:D:i:o:P:O:F:p:g:h", main_opts, NULL)) >= 0) {
		switch (ret) {
			case 'E':
				experiment_type = atoi(optarg);
				break;
			case 'f':
				freq = atoi(optarg);
				break;
			case 't':
				duration = atoi(optarg);
				break;
			case 'L':
				th_lo_per_lp = atof(optarg);
				break;
			case 'U':
				th_up_per_lp = atof(optarg);
				break;
			case 'l':
				th_lo_per_pd = atof(optarg);
				break;
			case 'u':
				th_up_per_pd = atof(optarg);
				break;
			case 'c':
				max_current = atof(optarg);
				break;
			case 'S':
				stimulation_type = atoi(optarg);
				break;
			case 'D':
				pulse_duration = atoi(optarg);
				break;
			case 'i':
				parse_channels(optarg, &(in_channels), &(n_in_chan));
				break;
			case 'o':
				parse_channels(optarg, &(out_channels), &(n_out_chan));
				break;
			case 'P':
				memset(serial_port_name, '\0', sizeof(serial_port_name));
				strcpy(serial_port_name, optarg);
				break;
			case 'O':
				output_factor = atof(optarg);
			case 'F':
				current_factor = atof(optarg);
				break;
			case 'p':
				light_threshold = atoi(optarg);
				break;
			case 'g':
				light_gain = atof(optarg);
				break;
			case 'h':
			default:
				do_print_usage();
				return 0;
		}
	}

	if(CURRENT_RAMP_TEST) duration = TOTAL_RAMP_TEST_DURATION;
	// Convert from seconds to points
	duration = duration * freq;
	pulse_duration = pulse_duration * freq;
	observation_time = observation_time * freq;
	period = (1.0 / freq) * NSEC_PER_SEC;

	// Apply output_factor to the current
	max_current = max_current / output_factor;

	if (n_out_chan < 1) {
		printf("Wrong number of output channels.\n");
		free(in_channels);
    	free(out_channels);
		return ERR;
	}

	// Init
	if (init_params(&params, &serial_stream, experiment_type, stimulation_type, n_in_chan, duration, freq, max_current, th_lo_per_pd, th_up_per_pd, th_lo_per_lp, th_up_per_lp) != OK) {
		printf("Wrong number of input channels.\n");
		free(in_channels);
    	free(out_channels);
		return ERR;
	}


	if(light_gain < 0)
	{
		std::cout << "Light gain ignored" << std::endl;
		std::cout << "Light threshold:" << light_threshold << std::endl;
	}
	else
	{
		std::cout << "Using light directly to current with gain " << light_gain << std::endl;
	}


	/****************************************************
    Open DAQ
    ****************************************************/
    if (daq_open_device((void**) &dsc) != OK) {
        fprintf(stderr, "RT_THREAD: error opening device.\n");

        return ERR;
    }

    if (daq_create_session ((void**) &dsc, &session) != OK) {
        fprintf(stderr, "RT_THREAD: error creating DAQ session.\n");
        daq_close_device ((void**) &dsc);

        return ERR;
    }

    printf("DAQ connected correctly\n");

    input_values = (double *) malloc (sizeof(double) * n_in_chan);
    output_values = (double *) malloc (sizeof(double) * n_out_chan);


    for (i = 0; i < n_out_chan; i++) {
        input_values[i] = 0.0;
    }
    for (i = 0; i < n_out_chan; i++) {
        output_values[i] = 0.0;
    }

    if (daq_write(session, n_out_chan, out_channels, output_values) != OK) {
        fprintf(stderr, "RT_THREAD: error writing to DAQ.\n");
        daq_close_device ((void**) &dsc);

        return ERR;
    }

    /****************************************************
    Open serial connection
    ****************************************************/
    if (params->serial_stream->IsOpen() == false){
		params->serial_stream->Open(serial_port_name);
		params->serial_stream->SetBaudRate(BaudRate::BAUD_19200);
		params->serial_stream->SetCharacterSize(CharacterSize::CHAR_SIZE_8);
		params->serial_stream->SetStopBits(StopBits::STOP_BITS_1);
	}
	else
		perror("Serial stream closed\n");

	printf("Channel/Column for PD intervals: %d\n", in_channels[INV_PD]);
	printf("Channel/Column for LP intervals: %d\n", in_channels[INV_LP]);


	// Stop robot for calibration
	// The robot will start when receiving the first cycle
	sleep(1);
	*(params->serial_stream) << "0,0\n";


	printf("Start observation (%ds) and interaction (%ds)\n", observation_time/freq, duration/freq);

	/****************************************************
    Observation
    ****************************************************/
    clock_gettime(CLOCK_MONOTONIC, &ts_target);
    ts_assign(&ts_start,  ts_target);
    ts_add_time(&ts_target, 0, period);


	for (i = 0; i < observation_time; i++) {
		/* Sleep */
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts_target, NULL);

		/* Wake up and get times */
        clock_gettime(CLOCK_MONOTONIC, &ts_iter);
        ts_substraction(&ts_start, &ts_iter, &ts_result);
        t_elapsed = (ts_result.tv_sec * NSEC_PER_SEC + ts_result.tv_nsec) * 0.001;

        ts_add_time(&ts_target, 0, period);

        /* Read from DAQ */
		if (daq_read(session, n_in_chan, in_channels, input_values) != 0) {

            for (i = 0; i < n_out_chan; i++) {
                output_values[i] = 0.0;
            }

            if (daq_write(session, n_out_chan, out_channels, output_values) != OK) {
                fprintf(stderr, "RT_THREAD: error writing to DAQ.\n");
                daq_close_device ((void**) &dsc);
                return ERR;
            }

            free(session);
            daq_close_device ((void**) &dsc);
		    free(input_values);
		    free(output_values);

            return ERR;
        }

        /* Update min and max in the temporal window */
        update_min_max_window_first(params, input_values);


	}

	printf("End calibration\n");



	/* Update amplitude parameters */
	update_amplitude(params);

	// Volver a empezar a leer el fichero para poder reutilizar los 10 primeros segundos del registro como calibracion
	// Descomentar si se usa READ_FROM_FILE=1

    /*if (daq_open_device((void**) &dsc) != OK) {
        fprintf(stderr, "RT_THREAD: error opening device.\n");

        return ERR;
    }*/

	/****************************************************
    Interaction
    ****************************************************/
    for (i = 0, drift_counter = 0; i < duration; i++, drift_counter++) {
		/* Sleep */
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts_target, NULL);

		/* Wake up and get times */
        clock_gettime(CLOCK_MONOTONIC, &ts_iter);
        ts_substraction(&ts_start, &ts_iter, &ts_result);
        t_elapsed = (ts_result.tv_sec * NSEC_PER_SEC + ts_result.tv_nsec) * 0.001;

        ts_add_time(&ts_target, 0, period);

        /* Read from serial */
		if (params->serial_stream->IsDataAvailable()) {
			
			params->serial_stream->get(next_char);
			light_value = (unsigned char) next_char;
			// printf("Light value %d\n", light_value);
		}


		/* Read from DAQ */
		if (daq_read(session, n_in_chan, in_channels, input_values) != 0) {
            for (i = 0; i < n_out_chan; i++) {
                output_values[i] = 0.0;
            }

            if (daq_write(session, n_out_chan, out_channels, output_values) != OK) {
                fprintf(stderr, "RT_THREAD: error writing to DAQ.\n");
                daq_close_device ((void**) &dsc);
                return ERR;
            }

            free(session);
            daq_close_device ((void**) &dsc);
		    free(input_values);
		    free(output_values);

            return ERR;
        }
        /*
        // Drift compensation
       update_min_max_window(params, input_values);

        //if (drift_counter > 0.5 * freq) {
        if (drift_counter > 2.5 * freq) {
        	update_amplitude(params);
			drift_counter = 0;
        }*/
 
        /* Burst detection and robot control */
        burst_detection(params, input_values, i);


        /* Stimulation */
		if (light_gain <= 0 or CURRENT_RAMP_TEST){
			if (light_value < light_threshold) {
				// printf("light_value and light threshold: %d %d\n",light_value,light_threshold );
				target_current = max_current;
			} else {
				target_current = 0.0;
			}

			if(CURRENT_RAMP_TEST) {
				target_current = 0.0;
				if(i > (TOTAL_RAMP_TEST_DURATION-RAMP_DURATION)*freq/2) { // Wait some seconds
					target_current = MAX_TEST_CURRENT;
					current_factor = 1./RAMP_DURATION;
				}
			}


        	select_stimulus(params, output_values, target_current, current_factor);

		} else 
		{
			//if(light_value > MAX_LIGHT)
			//	light_value = MAX_LIGHT;
			target_current = target_current*0.99 + 0.01*(1-(float)(light_value)/MAX_LIGHT) / light_gain; // 100
			output_values[0] = -target_current; //WARNING: CURRENT IS ALWAYS NEGATIVE
			printf("Light value %d norm %f target current%f\n",
					light_value,(float)(light_value/MAX_LIGHT),  target_current );
		}


   		/* Write to DAQ */
        if (daq_write(session, n_out_chan, out_channels, output_values) != OK) {
	        fprintf(stderr, "RT_THREAD: error writing to DAQ.\n");
	        daq_close_device ((void**) &dsc);

	        return ERR;
	    }


	    /* Save time and current */
	    params->data[CURRENT][i] = output_values[0] * output_factor;
        params->data[REALTIME][i] = t_elapsed;
	}


    // Reset Arduino
	*(params->serial_stream) << "0,0\n";


	/****************************************************
    Write to file
    ****************************************************/
    printf("Ended experiment. Saving data to file...\n");
    char * outname = write_to_file(params, duration);
    printf("Data saved!\n");



	/****************************************************
    Clean up and finish
    ****************************************************/

	/*Send zero to DAQ*/
    for (i = 0; i < n_out_chan; i++) {
        output_values[i] = 0.0;
    }
    if (daq_write(session, n_out_chan, out_channels, output_values) != OK) {
        fprintf(stderr, "RT_THREAD: error writing to DAQ.\n");
        daq_close_device ((void**) &dsc);

        return ERR;
    }

    free(session);
    daq_close_device ((void**) &dsc);
    free(input_values);
    free(output_values);

    free(in_channels);
    free(out_channels);
    free_params(&params);

    
    printf("Plotting result with python\n");
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "python plot_controller.py %s", outname);
    system(cmd);
    return OK;
}
