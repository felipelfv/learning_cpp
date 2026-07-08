#include <RcppArmadillo.h>
// [[Rcpp::depends(RcppArmadillo)]]

// [[Rcpp::export]]
Rcpp::List ols_full(const arma::mat& X, const arma::colvec& y,
                    std::string method = "qr") {
  int n = X.n_rows, k = X.n_cols;

  arma::colvec coef;
  arma::colvec xtx_inv_diag;   // diagonal of (x'x)^-1, needed for the se's

  if (method == "qr") {
    // factor x = qr instead of forming x'x, which squares the condition number
    arma::mat Q, R;
    arma::qr_econ(Q, R, X);
    coef = arma::solve(arma::trimatu(R), Q.t() * y);

    // (x'x)^-1 = r^-1 r^-t, so its diagonal is the row sums of squares of r^-1
    arma::mat Rinv = arma::inv(arma::trimatu(R));
    xtx_inv_diag = arma::sum(arma::square(Rinv), 1);
  } else if (method == "normal") {
    // textbook: (x'x)^-1 x'y
    arma::mat XtX_inv = arma::inv(X.t() * X);
    coef = XtX_inv * X.t() * y;
    xtx_inv_diag = arma::diagvec(XtX_inv);
  } else {
    Rcpp::stop("method must be 'qr' or 'normal'");
  }

  arma::colvec resid = y - X * coef;
  double sig2 = arma::as_scalar(resid.t() * resid) / (n - k);
  arma::colvec se = arma::sqrt(sig2 * xtx_inv_diag);

  return Rcpp::List::create(
    Rcpp::Named("coefficients") = coef,
    Rcpp::Named("stderr")       = se,
    Rcpp::Named("method")       = method
  );
}
