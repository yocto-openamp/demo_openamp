/*
 * Log backend which writes to the RAM console.
 *
 * The resource table announces the RAM console as remoteproc trace buffer:
 *   cat /sys/kernel/debug/remoteproc/remoteprocX/trace0
 */

#include <zephyr/logging/log_backend.h>
#include <zephyr/logging/log_backend_std.h>
#include <zephyr/logging/log_output.h>
#include <zephyr/sys/printk.h>

static uint8_t output_buffer[64];

static int char_out(uint8_t *data, size_t length, void *ctx)
{
	ARG_UNUSED(ctx);

	for (size_t i = 0; i < length; i++) {
		printk("%c", data[i]);
	}
	return length;
}

LOG_OUTPUT_DEFINE(log_output_trace, char_out, output_buffer, sizeof(output_buffer));

static void process(const struct log_backend *const backend, union log_msg_generic *msg)
{
	ARG_UNUSED(backend);

	log_output_msg_process(&log_output_trace, &msg->log,
			       LOG_OUTPUT_FLAG_LEVEL | LOG_OUTPUT_FLAG_TIMESTAMP |
				       LOG_OUTPUT_FLAG_FORMAT_TIMESTAMP);
}

static void panic(const struct log_backend *const backend)
{
	ARG_UNUSED(backend);

	log_output_flush(&log_output_trace);
}

static const struct log_backend_api log_backend_trace_api = {
	.process = process,
	.panic = panic,
};

LOG_BACKEND_DEFINE(log_backend_trace, log_backend_trace_api, true);
