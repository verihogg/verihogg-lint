module subroutine_indices;
  int a[4], i;
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  function automatic void ansi(input int i, j);
    int k;
    a[i] = a[i]; // expect-error at columns 5
    a[k] <= a[k]; // expect-error at columns 5
    q[i +: 4] = q[i +: 4]; // expect-error at columns 5
    items[j].x = items[j].x; // expect-error at columns 5
    begin : inner
      int i;
      a[i] = a[i]; // expect-error at columns 7
    end
    a[i] = a[i]; // expect-error at columns 5
  endfunction
  function automatic void nonansi;
    input int i, j;
    int k;
    a[i] = a[i]; // expect-error at columns 5
    a[j] = a[j]; // expect-error at columns 5
    a[k] = a[k]; // expect-error at columns 5
  endfunction
  task automatic ansi_task(input int i, output int j, ref int k);
    int local_index;
    a[i] = a[i]; // expect-error at columns 5
    a[j] = a[j]; // expect-error at columns 5
    a[k] = a[k]; // expect-error at columns 5
    a[local_index] = a[local_index]; // expect-error at columns 5
  endtask
  task automatic nonansi_task;
    input int i, j;
    int k;
    a[i] = a[i]; // expect-error at columns 5
    a[j] = a[j]; // expect-error at columns 5
    a[k] = a[k]; // expect-error at columns 5
  endtask
  function void outer_index();
    a[i] = a[i]; // expect-error at columns 5
  endfunction
endmodule
