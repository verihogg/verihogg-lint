module context_indices(input int i);
  int a[4];
  generate
    if (1) begin : selected
      int j;
      initial begin
        a[i] = a[i];
        a[j] = a[j];
      end
      if (1) begin : inner
        localparam int I = 1;
        initial a[I] = a[I];
      end
    end
    for (genvar g = 0; g < 2; g++) begin : generated
      initial a[g] = a[g];
    end
  endgenerate
  initial fork
    a[i] = a[i];
    begin : branch
      int i;
      a[i] = a[i];
      a[i] = a[context_indices.i];
    end
  join
  initial begin
    int j;
    repeat (2) a[j] = a[j];
    while (j < 2) begin a[j] = a[j]; j++; end
    do begin a[j] = a[j]; j++; end while (j < 4);
  end
endmodule

interface context_bus(input int i, j);
  int a[4], local_index;
  initial begin
    a[i] = a[i];
    a[local_index] = a[local_index];
    a[i] = a[j];
  end
  task automatic t(input int k);
    a[k] = a[k];
  endtask
endinterface

interface context_legacy(i, j);
  input int i, j;
  int a[4];
  initial a[i] = a[i];
endinterface
