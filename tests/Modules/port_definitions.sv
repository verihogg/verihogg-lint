module gate3(input logic enable, data_in, output logic data_out);
  assign data_out = enable & data_in;
endmodule

module mux4(sel, a, b, y);
  input logic sel, a, b;
  output logic y;
  assign y = sel ? a : b;
endmodule

module buffer2(input logic data_in, output logic data_out);
  assign data_out = data_in;
endmodule

interface bus3(input logic clk, ready, valid);
endinterface

program monitor3(input logic clk, ready, valid);
endprogram

module library_wrapper(input logic enable, data_in, output logic data_out);
  gate3 gate_i(enable, data_in, data_out);
endmodule
