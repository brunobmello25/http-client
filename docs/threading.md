# Threading: HTTP Requests

Pattern: message-passing via `core:sync/chan`. Main thread nunca compartilha ponteiros com workers.

## Tipos

```odin
import "core:sync/chan"

RequestJob :: struct {
    request_id: string,
    method:     HTTP_Method,
    url:        string,
    headers:    []Header, // cópia, não slice do original
}

RequestResult :: struct {
    request_id: string,
    status:     int,
    body:       string,
    err:        string,
}

WorkerCtx :: struct {
    jobs:    chan.Chan(RequestJob),
    results: chan.Chan(RequestResult),
}
```

## State

```odin
State :: struct {
    // ...
    worker_ctx:  WorkerCtx,
    loading_ids: map[string]bool,
}
```

Inicializar no setup:

```odin
state.worker_ctx.jobs,    _ = chan.create_buffered(chan.Chan(RequestJob),    64, allocator)
state.worker_ctx.results, _ = chan.create_buffered(chan.Chan(RequestResult), 64, allocator)

t := thread.create(worker_proc)
t.data = &state.worker_ctx
thread.start(t)
```

## Worker thread

```odin
worker_proc :: proc(t: ^thread.Thread) {
    ctx := cast(^WorkerCtx)t.data
    for {
        job := chan.recv(ctx.jobs) // bloqueia até ter job
        result := execute_http(job)
        chan.send(ctx.results, result)
    }
}
```

## On click (main thread)

Snapshot dos dados — nunca passar ponteiro:

```odin
job := RequestJob{
    request_id = strings.clone(req.id),
    method     = req.method,
    url        = strings.clone(string(req.url_buf[:])),
}
state.loading_ids[req.id] = true
chan.send(state.worker_ctx.jobs, job)
```

## Poll de resultados (cada frame)

```odin
_poll_results :: proc(state: ^State) {
    for {
        result, ok := chan.try_recv(state.worker_ctx.results)
        if !ok do break
        delete(state.loading_ids, result.request_id)
        _apply_result(state, result)
    }
}
```

Chamar `_poll_results` no início do frame loop, antes de renderizar.

## Runner futuro

Mesma estrutura — enviar N jobs no `jobs` chan. Workers consomem em paralelo se usar pool de threads. Resultados chegam no mesmo `results` chan, identificados por `request_id`.
