module subroutine_indices;
  int a[4], i;
  function automatic void ansi(input int i);
    int local_index;
    a[i] = a[i]; // expect-error at columns 5
    a[local_index] = a[local_index]; // expect-error at columns 5
    a[i] = a[subroutine_indices.i];
  endfunction
  function automatic void nonansi;
    input int i;
    a[i] = a[i]; // expect-error at columns 5
  endfunction
  task automatic ansi_task(ref int i);
    a[i] = a[i]; // expect-error at columns 5
  endtask
  task automatic nonansi_task;
    input int i;
    a[i] = a[i]; // expect-error at columns 5
  endtask
endmodule
