package app

import "core:thread"
import "core:time"

run_request :: proc(t: ^thread.Thread) {
	request := cast(^Request)t.data

	// TODO: mutex on request
	request.loading = true
	defer request.loading = false

	time.sleep(2 * time.Second)
}
