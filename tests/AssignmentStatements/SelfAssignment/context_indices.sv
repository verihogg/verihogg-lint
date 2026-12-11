module context_indices(input int i);
  int a[4];
  generate
    if (1) begin : selected
      int j;
      initial begin
        a[i] = a[i]; // expect-error at columns 9
        a[j] = a[j]; // expect-error at columns 9
      end
      if (1) begin : inner
        localparam int I = 1;
        initial a[I] = a[I]; // expect-error at columns 17
      end
    end
    for (genvar g = 0; g < 2; g++) begin : generated
      initial a[g] = a[g]; // expect-error at columns 15
    end
  endgenerate
  initial fork
    a[i] = a[i]; // expect-error at columns 5
    begin : branch
      int i;
      a[i] = a[i]; // expect-error at columns 7
      a[i] = a[context_indices.i];
    end
  join
  initial begin
    int j;
    repeat (2) a[j] = a[j]; // expect-error at columns 16
    while (j < 2) begin a[j] = a[j]; j++; end // expect-error at columns 25
    do begin a[j] = a[j]; j++; end while (j < 4); // expect-error at columns 14
  end
endmodule

interface context_bus(input int i, j);
  int a[4], local_index;
  initial begin
    a[i] = a[i]; // expect-error at columns 5
    a[local_index] = a[local_index]; // expect-error at columns 5
    a[i] = a[j];
  end
  task automatic t(input int k);
    a[k] = a[k]; // expect-error at columns 5
  endtask
endinterface

interface context_legacy(i, j);
  input int i, j;
  int a[4];
  initial a[i] = a[i]; // expect-error at columns 11
endinterface
