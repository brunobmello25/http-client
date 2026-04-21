package app

import "core:thread"
import "core:time"

run_request :: proc(t: ^thread.Thread) {
	request := cast(^Request)t.data

	time.sleep(3 * time.Second)

	request.loading = false
}
