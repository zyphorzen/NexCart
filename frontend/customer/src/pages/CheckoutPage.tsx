import { useState } from "react";
import { Link, useNavigate } from "react-router-dom";

import { ApiError } from "../api/errors";
import { createOrder } from "../api/orders";
import type { CreateAddressInput } from "../api/types";
import { useCart } from "../cart/useCart";
import { formatPrice } from "../catalog/format";
import { formatAddressLines } from "../checkout/format";
import { AddressForm } from "../components/checkout/AddressForm";
import { useAddresses } from "../hooks/useAddresses";

export function CheckoutPage() {
  const { state: cartState, reload: reloadCart } = useCart();
  const { state: addressesState, retry: retryAddresses, addAddress } = useAddresses();
  const navigate = useNavigate();
  const [selectedAddressId, setSelectedAddressId] = useState<number | null>(null);
  const [showAddressForm, setShowAddressForm] = useState(false);
  const [submitting, setSubmitting] = useState(false);
  const [submitError, setSubmitError] = useState<string | null>(null);
  const addresses = addressesState.status === "success" ? addressesState.addresses : [];
  const defaultAddressId = (addresses.find((address) => address.is_default) ?? addresses[0])?.id ?? null;
  const effectiveSelectedAddressId =
    selectedAddressId !== null && addresses.some((address) => address.id === selectedAddressId)
      ? selectedAddressId
      : defaultAddressId;

  const handleAddAddress = async (input: CreateAddressInput): Promise<void> => {
    const created = await addAddress(input);
    setSelectedAddressId(created.id);
    setShowAddressForm(false);
  };

  const handlePlaceOrder = async (): Promise<void> => {
    if (effectiveSelectedAddressId === null) {
      setSubmitError("Select a shipping address before placing your order.");
      return;
    }
    setSubmitting(true);
    setSubmitError(null);
    try {
      const response = await createOrder(effectiveSelectedAddressId);
      reloadCart();
      void navigate(`/orders/${response.data.id}/confirmation`, { replace: true });
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        setSubmitError(caught.message);
      } else {
        setSubmitError("Unable to place your order. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  const cartReady = cartState.status === "ready";
  const hasUnavailable = cartReady && cartState.cart.items.some((item) => !item.is_available);
  const canPlaceOrder =
    cartReady &&
    !hasUnavailable &&
    addressesState.status === "success" &&
    effectiveSelectedAddressId !== null &&
    !submitting;

  return (
    <section className="space-y-8">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Shopping</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Checkout</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Choose a shipping address and review your order before placing it.
        </p>
      </header>

      {(cartState.status === "idle" || cartState.status === "loading") && (
        <div role="status" aria-live="polite" className="rounded-2xl border border-slate-200 bg-white p-8 shadow-sm">
          <p className="text-sm font-medium text-slate-600">Loading your cart...</p>
        </div>
      )}

      {cartState.status === "error" && (
        <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
          <p>{cartState.message}</p>
          <button
            type="button"
            onClick={reloadCart}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
        </div>
      )}

      {cartState.status === "ready" && cartState.cart.items.length === 0 && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-lg font-semibold text-slate-900">Your cart is empty</h2>
          <p className="mt-2 text-sm text-slate-600">Add products to your cart before checking out.</p>
          <Link
            to="/products"
            className="mt-5 inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Browse products
          </Link>
        </div>
      )}

      {cartReady && cartState.cart.items.length > 0 && (
        <div className="grid gap-8 lg:grid-cols-[minmax(0,1fr)_20rem] lg:items-start">
          <section aria-labelledby="shipping-heading" className="space-y-4">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <h2 id="shipping-heading" className="text-lg font-semibold text-slate-900">
                Shipping address
              </h2>
              {addressesState.status === "success" &&
                addressesState.addresses.length > 0 &&
                !showAddressForm && (
                  <button
                    type="button"
                    onClick={() => {
                      setShowAddressForm(true);
                    }}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                  >
                    Add a new address
                  </button>
                )}
            </div>

            {addressesState.status === "loading" && (
              <div
                role="status"
                aria-live="polite"
                className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
              >
                <p className="text-sm font-medium text-slate-600">Loading your addresses...</p>
              </div>
            )}

            {addressesState.status === "error" && (
              <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
                <p>{addressesState.message}</p>
                <button
                  type="button"
                  onClick={retryAddresses}
                  className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
                >
                  Try again
                </button>
              </div>
            )}

            {addressesState.status === "success" && addressesState.addresses.length === 0 && (
              <div className="space-y-4">
                <p className="rounded-2xl border border-slate-200 bg-white p-5 text-sm text-slate-600 shadow-sm">
                  You do not have a saved shipping address yet. Add one to continue.
                </p>
                <AddressForm submitLabel="Save address" onSubmit={handleAddAddress} />
              </div>
            )}

            {addressesState.status === "success" && addressesState.addresses.length > 0 && (
              <fieldset className="space-y-4">
                <legend className="sr-only">Shipping address</legend>
                <div className="space-y-3">
                  {addressesState.addresses.map((address) => {
                    const isSelected = effectiveSelectedAddressId === address.id;
                    return (
                      <label
                        key={address.id}
                        className={`flex cursor-pointer gap-3 rounded-2xl border p-4 shadow-sm transition-colors ${
                          isSelected
                            ? "border-brand-600 bg-brand-50/40"
                            : "border-slate-200 bg-white hover:border-slate-300"
                        }`}
                      >
                        <input
                          type="radio"
                          name="shipping-address"
                          value={address.id}
                          checked={isSelected}
                          onChange={() => {
                            setSelectedAddressId(address.id);
                            setSubmitError(null);
                          }}
                          disabled={submitting}
                          className="mt-1 size-4 shrink-0 text-brand-600 focus:ring-brand-500"
                        />
                        <span className="min-w-0 space-y-1 text-sm">
                          <span className="flex flex-wrap items-center gap-2">
                            <span className="font-semibold text-slate-900">{address.label}</span>
                            {address.is_default && (
                              <span className="rounded-full bg-brand-100 px-2 py-0.5 text-xs font-medium text-brand-700">
                                Default
                              </span>
                            )}
                          </span>
                          <span className="block font-medium text-slate-700">{address.recipient_name}</span>
                          <span className="block text-slate-600">{address.phone}</span>
                          {formatAddressLines(address).map((line, index) => (
                            <span key={index} className="block text-slate-600">
                              {line}
                            </span>
                          ))}
                        </span>
                      </label>
                    );
                  })}
                </div>

                {showAddressForm && (
                  <AddressForm
                    submitLabel="Save address"
                    onSubmit={handleAddAddress}
                    onCancel={() => {
                      setShowAddressForm(false);
                    }}
                  />
                )}
              </fieldset>
            )}
          </section>

          <aside aria-labelledby="checkout-summary-heading" className="lg:sticky lg:top-6">
            <div className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
              <h2 id="checkout-summary-heading" className="text-base font-semibold text-slate-900">
                Order summary
              </h2>

              <ul className="space-y-3 text-sm">
                {cartState.cart.items.map((item) => (
                  <li key={item.id} className="flex items-start justify-between gap-3">
                    <span className="min-w-0 text-slate-700">
                      <span className="block font-medium text-slate-900">{item.name}</span>
                      <span className="block text-xs text-slate-500">
                        Qty {item.quantity} &times; {formatPrice(item.price)}
                      </span>
                    </span>
                    <span className="shrink-0 font-medium text-slate-900">{formatPrice(item.line_total)}</span>
                  </li>
                ))}
              </ul>

              <dl className="space-y-2 border-t border-slate-200 pt-3 text-sm">
                <div className="flex items-center justify-between gap-3 text-slate-600">
                  <dt>Subtotal</dt>
                  <dd className="font-medium text-slate-900">{formatPrice(cartState.cart.subtotal)}</dd>
                </div>
                <div className="flex items-center justify-between gap-3 text-base">
                  <dt className="font-semibold text-slate-900">Total</dt>
                  <dd className="font-semibold text-slate-900">{formatPrice(cartState.cart.subtotal)}</dd>
                </div>
              </dl>

              {hasUnavailable && (
                <div role="alert" className="space-y-2 rounded-xl border border-rose-200 bg-rose-50 p-3 text-sm text-rose-800">
                  <p>Some items in your cart are unavailable. Adjust or remove them before placing your order.</p>
                  <Link to="/cart" className="inline-flex font-semibold underline underline-offset-2">
                    Return to cart
                  </Link>
                </div>
              )}

              {submitError !== null && (
                <div
                  role="alert"
                  className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
                >
                  {submitError}
                </div>
              )}

              <button
                type="button"
                onClick={() => {
                  void handlePlaceOrder();
                }}
                disabled={!canPlaceOrder}
                className="inline-flex w-full items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500 disabled:opacity-70"
              >
                {submitting ? "Placing order..." : "Place order"}
              </button>

              <Link
                to="/cart"
                className="inline-flex w-full items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
              >
                Back to cart
              </Link>
            </div>
          </aside>
        </div>
      )}
    </section>
  );
}
