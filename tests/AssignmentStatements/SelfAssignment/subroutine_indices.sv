module subroutine_indices;
  int a[4], i;
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  function automatic void ansi(input int i, j);
    int k;
    a[i] = a[i];
    a[k] <= a[k];
    q[i +: 4] = q[i +: 4];
    items[j].x = items[j].x;
    begin : inner
      int i;
      a[i] = a[i];
    end
    a[i] = a[i];
  endfunction
  function automatic void nonansi;
    input int i, j;
    int k;
    a[i] = a[i];
    a[j] = a[j];
    a[k] = a[k];
  endfunction
  task automatic ansi_task(input int i, output int j, ref int k);
    int local_index;
    a[i] = a[i];
    a[j] = a[j];
    a[k] = a[k];
    a[local_index] = a[local_index];
  endtask
  task automatic nonansi_task;
    input int i, j;
    int k;
    a[i] = a[i];
    a[j] = a[j];
    a[k] = a[k];
  endtask
  function void outer_index();
    a[i] = a[i];
  endfunction
endmodule
