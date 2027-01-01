import { useState } from "react";

import { addressToFormValues, toUpdateAddressInput } from "../checkout/addressValidation";
import { formatAddressLines } from "../checkout/format";
import { AddressForm } from "../components/checkout/AddressForm";
import { useAddresses } from "../hooks/useAddresses";
import { ApiError } from "../api/errors";
import type { Address, CreateAddressInput } from "../api/types";

export function AddressesPage() {
  const {
    state,
    retry,
    addAddress,
    updateAddress,
    removeAddress,
  } = useAddresses();
  const [showCreateForm, setShowCreateForm] = useState(false);
  const [editingAddressId, setEditingAddressId] = useState<number | null>(null);
  const [busyAddressId, setBusyAddressId] = useState<number | null>(null);
  const [actionError, setActionError] = useState<string | null>(null);

  const handleCreate = async (input: CreateAddressInput): Promise<void> => {
    setActionError(null);
    await addAddress(input);
    setShowCreateForm(false);
  };

  const handleUpdate = async (addressId: number, input: CreateAddressInput): Promise<void> => {
    setActionError(null);
    await updateAddress(addressId, input);
    setEditingAddressId(null);
  };

  const handleSetDefault = async (address: Address): Promise<void> => {
    setActionError(null);
    setBusyAddressId(address.id);
    try {
      await updateAddress(address.id, { is_default: true });
    } catch (caught: unknown) {
      setActionError(
        caught instanceof ApiError ? caught.message : "Unable to update this address. Please try again.",
      );
    } finally {
      setBusyAddressId(null);
    }
  };

  const handleDelete = async (addressId: number): Promise<void> => {
    setActionError(null);
    setBusyAddressId(addressId);
    try {
      await removeAddress(addressId);
      if (editingAddressId === addressId) {
        setEditingAddressId(null);
      }
    } catch (caught: unknown) {
      setActionError(
        caught instanceof ApiError ? caught.message : "Unable to delete this address. Please try again.",
      );
    } finally {
      setBusyAddressId(null);
    }
  };

  return (
    <section aria-labelledby="addresses-heading" className="space-y-5">
      <div className="flex flex-wrap items-start justify-between gap-3">
        <div>
          <h2 id="addresses-heading" className="text-2xl font-bold tracking-tight text-slate-900">
            Addresses
          </h2>
          <p className="mt-2 max-w-2xl text-sm leading-6 text-slate-600">
            Save shipping destinations and choose which one should be used by default.
          </p>
        </div>
        {state.status === "success" && !showCreateForm && (
          <button
            type="button"
            onClick={() => {
              setActionError(null);
              setEditingAddressId(null);
              setShowCreateForm(true);
            }}
            className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Add address
          </button>
        )}
      </div>

      {state.status === "loading" && (
        <div role="status" aria-live="polite" className="space-y-4">
          <p className="text-sm font-medium text-slate-600">Loading your addresses...</p>
          {[0, 1].map((item) => (
            <div key={item} className="h-32 animate-pulse rounded-2xl border border-slate-200 bg-slate-100" />
          ))}
        </div>
      )}

      {state.status === "error" && (
        <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
          <p>{state.message}</p>
          <button
            type="button"
            onClick={retry}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
        </div>
      )}

      {state.status === "success" && (
        <div className="space-y-4">
          {actionError !== null && (
            <div role="alert" className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800">
              {actionError}
            </div>
          )}

          {showCreateForm && (
            <AddressForm
              submitLabel="Save address"
              onSubmit={handleCreate}
              onCancel={() => {
                setShowCreateForm(false);
              }}
            />
          )}

          {state.addresses.length === 0 && !showCreateForm && (
            <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
              <h3 className="text-lg font-semibold text-slate-900">No saved addresses</h3>
              <p className="mt-2 text-sm text-slate-600">
                Add a shipping address to make checkout faster.
              </p>
            </div>
          )}

          {state.addresses.length > 0 && (
            <ul className="space-y-4">
              {state.addresses.map((address) => {
                const isEditing = editingAddressId === address.id;
                const isBusy = busyAddressId === address.id;
                return (
                  <li key={address.id}>
                    {isEditing ? (
                      <AddressForm
                        key={address.id}
                        submitLabel="Save changes"
                        initialValues={addressToFormValues(address)}
                        buildInput={(values) => toUpdateAddressInput(values)}
                        onSubmit={(input) => handleUpdate(address.id, input)}
                        onCancel={() => {
                          setEditingAddressId(null);
                        }}
                      />
                    ) : (
                      <article className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
                        <div className="flex flex-wrap items-start justify-between gap-3">
                          <div className="min-w-0">
                            <div className="flex flex-wrap items-center gap-2">
                              <h3 className="text-base font-semibold text-slate-900">{address.label}</h3>
                              {address.is_default && (
                                <span className="rounded-full bg-brand-100 px-2 py-0.5 text-xs font-medium text-brand-700">
                                  Default
                                </span>
                              )}
                            </div>
                            <p className="mt-2 text-sm font-medium text-slate-800">{address.recipient_name}</p>
                            <p className="text-sm text-slate-600">{address.phone}</p>
                            <div className="mt-1 space-y-0.5 text-sm text-slate-600">
                              {formatAddressLines(address).map((line, index) => (
                                <p key={index}>{line}</p>
                              ))}
                            </div>
                          </div>

                          <div className="flex flex-wrap gap-2">
                            {!address.is_default && (
                              <button
                                type="button"
                                disabled={isBusy}
                                onClick={() => {
                                  void handleSetDefault(address);
                                }}
                                className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                              >
                                Set as default
                              </button>
                            )}
                            <button
                              type="button"
                              disabled={isBusy}
                              onClick={() => {
                                setActionError(null);
                                setShowCreateForm(false);
                                setEditingAddressId(address.id);
                              }}
                              className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                            >
                              Edit
                            </button>
                            <button
                              type="button"
                              disabled={isBusy}
                              onClick={() => {
                                void handleDelete(address.id);
                              }}
                              className="rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50 disabled:cursor-not-allowed disabled:opacity-60"
                            >
                              Delete
                            </button>
                          </div>
                        </div>
                      </article>
                    )}
                  </li>
                );
              })}
            </ul>
          )}
        </div>
      )}
    </section>
  );
}
