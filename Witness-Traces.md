# Witness Traces

## Theta Witness (nanomsg use-after-free)

YAML witness trace from Theta KIND backend:

```yaml
- entry_type: 'violation_sequence'
  metadata:
    format_version: '2.1'
    uuid: '5de75bd7-5080-4c10-aab0-4fbe8d56b3a5'
    creation_time: '2026-10-24T07:43:13Z'
    producer:
      name: 'Theta'
      version: 'no version found'
    task:
      input_files:
      - 'nanomsg_socket.c'
      input_file_hashes:
        '/tmp/nanomsg_socket.c': 'a0425d28b06d3c1bd93fd23e9a0467c740028399a767c0be5d0cf7d8ef333268'
      specification: 'CHECK( init(main()), LTL(G valid-deref) )'
      data_model: 'LP64'
      language: 'C'
  content:
  - segment:
    - waypoint:
        type: 'target'
        location:
          file_name: 'nanomsg_socket.c'
          line: 83
          column: 3
        action: 'follow'
```

## Sample CPAchecker Counterexample

The CPAchecker counterexample for the cpp-httplib UAF test:

```
Counterexample:
  State 1: main() entry
  State 2: Buffer::Buffer(16) — malloc returns 0x50a000000000
  State 3: Buffer::get()[0..5] = "hello"
  State 4: Buffer::clear() — free(0x50a000000000)
  State 5: Buffer::get() returns 0x50a000000000 (dangling)
  State 6: ptr[0] — valid-deref violation: dereference of freed pointer
```
