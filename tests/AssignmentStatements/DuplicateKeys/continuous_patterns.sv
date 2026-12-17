module continuous_patterns;
  localparam int UART_IRQ = 1;
  localparam int I = UART_IRQ;
  wire [3:0] a, b;
  logic [3:0] selected[2];
  wire [7:0] irq_mask[4], clean_irq_mask[4];
  wire [3:0] initialized = '{I: 1, 1: 0, default: 0}; // expect-error at columns 36
  wire [3:0] initialized_clean = '{I: 1, 2: 0, default: 0};
  int parenthesized[4], parenthesized_clean[4];
  typedef int Row[4];
  Row alias_value, typed_value;
  byte atomic_value;
  int nested[2][4];
  typedef logic [1:0] PairBits;
  wire [1:0][1:0] packed_nested;
  wire [3:0] positional, replicated;
  assign (strong1, pull0) #1 a = '{I: 1, 1: 0, default: 0}, // expect-error at columns 42
                            b = '{I: 1, 2: 0, default: 0};
  assign selected[0] = '{I: 1, 1: 0, default: 0}; // expect-error at columns 32
  assign selected[1] = '{I: 1, 2: 0, default: 0};
  assign irq_mask = '{(UART_IRQ + 1): 8'h04, 2: 8'h08, default: '0}; // expect-error at columns 46
  assign clean_irq_mask = '{(UART_IRQ + 1): 8'h04, 3: 8'h08, default: '0};
  assign alias_value = '{I: 10, 1: 20, default: 0}; // expect-error at columns 33
  assign typed_value = Row'{I: 10, 1: 20, default: 0}; // expect-error at columns 36
  assign atomic_value = '{I: 1, 1: 0, default: 0}; // expect-error at columns 33
  assign nested = '{0: '{I: 10, 1: 20, default: 0}, // expect-error at columns 33
                    default: Row'{default: 0}};
  assign packed_nested = '{0: '{I: 1, 1: 0, default: 0}, // expect-error at columns 39
                           default: PairBits'{default: 0}};
  assign positional = '{1, 1, 1, 1};
  assign replicated = '{4{1'b1}};
  assign parenthesized = (('{I: 10, 1: 20, default: 0})); // expect-error at columns 37
  assign parenthesized_clean = ('{I: 10, 2: 20, default: 0});
endmodule
