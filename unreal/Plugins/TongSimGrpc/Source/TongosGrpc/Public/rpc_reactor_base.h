#pragma once
#include "rpc_stream_rw.h"
#include "CoreMinimal.h"
#include "Debug/TSGrpcMessageDebugSubsystem.h"

namespace tongos
{
	namespace detail
	{
		template <typename Request>
		class RpcReactorUnaryBase;
		template <typename Request, typename Response>
		class RpcReactorUnarySync;

		class RpcReactorFinisher
		{
		public:
			virtual void finish(const ResponseStatus&) = 0;
		};
	} // namespace detail

	class RpcReactorBase : virtual public detail::RpcReactorFinisher
	{
	public:
		RpcReactorBase()
		{
			rpc_stream_rw = MakeShareable(new RpcStreamRW);
		}

		using unique_ptr = std::unique_ptr<RpcReactorBase>;

		virtual ~RpcReactorBase()
		{
		};

		void tryCancel(ResponseStatus status) { rpc_stream_rw->tryCancel(); }

		// Always call finish when stream processing ends, including on errors, so the client can disconnect.
		// Do not read or write after finish.
		void finish(const ResponseStatus& status) override { rpc_stream_rw->finish(status); }

		// Capture sharedSelf when starting a thread to keep this reactor alive.
		template <typename Reactor>
		std::shared_ptr<Reactor> sharedSelf()
		{
			return {shared_self_, (Reactor*)(shared_self_.get())};
		}

		std::shared_ptr<RpcReactorBase> sharedSelf() { return shared_self_; }

	protected:
		// Triggered when the client disconnects or the server calls tryCancel.
		// Use this callback to cancel server work promptly after a connection error.
		virtual void onCancel()
		{
		}

	private:
		friend class RpcRouter;
		template <typename Request>
		friend class detail::RpcReactorUnaryBase;
		template <typename Request, typename Response>
		friend class RpcReactorUnary;
		template <typename Request, typename Response>
		friend class RpcReactorUnarySync;
		template <typename Request, typename Response>
		friend class RpcReactorUnarySyncHandler;
		template <typename Request, typename Response>
		friend class RpcReactorServerStreaming;
		template <typename Request, typename Response>
		friend class RpcReactorBidiStreaming;
		void init() { shared_self_ = std::shared_ptr<RpcReactorBase>(this); }

		virtual void onFinish()
		{
			// Keep a local copy to prevent recursive shared_ptr destruction.
			auto backup = shared_self_;
			shared_self_.reset();
		}

		virtual void handleRequest(RpcEvent& rpc_event) = 0;

		virtual void handleRequestDone(RpcEvent& rpc_event)
		{
		};
		virtual void handleCall(RpcEvent& rpc_event) = 0;

		void handle(RpcEvent rpc_event)
		{
			switch (rpc_event.event_type())
			{
			case RpcEventType::CALL:
				handleCall(rpc_event);
				break;
			case RpcEventType::REQUEST:
				handleRequest(rpc_event);
				break;
			case RpcEventType::REQUEST_DONE:
				handleRequestDone(rpc_event);
				break;
			case RpcEventType::CANCEL:
				onCancel();
				break;
			case RpcEventType::FINISH:
				onFinish();
				break;
			default:
				throw RpcException("internal error: unknown rpc message type");
			}
		}

		void bindRpcStream(RpcEvent& rpc_event)
		{
			this->rpc_stream_rw->bind(rpc_event.rpc_stream());
		}

		TSharedPtr<RpcStreamRW> rpc_stream_rw;
		std::shared_ptr<RpcReactorBase> shared_self_;

	public:
		TSharedPtr<RpcStreamRW> GetRpcStream()
		{
			return rpc_stream_rw;
		}
	};

	template <typename Handler, typename... Args>
	static std::invoke_result_t<Handler, Args...> invokeHandler(Handler&& handler,
	                                                            Args&&... args)
	{
		try
		{
			return std::invoke(std::forward<Handler>(handler),
			                   std::forward<Args>(args)...);
		}
		catch (std::exception& e)
		{
			std::ostringstream oss;
			oss << "handler throwed exception: " << e.what();
			throw RpcException{grpc::StatusCode::INTERNAL, oss.str()};
		} catch (...)
		{
			throw RpcException{
				grpc::StatusCode::INTERNAL,
				"handler throwed unknown exception"
			};
		}
	}

	namespace detail
	{
		template <typename Request>
		class RpcReactorUnaryBase : public RpcReactorBase
		{
		protected:
			// Never block in onXXX callbacks or reactor destructors (for example, thread.join()); doing so stalls message processing.
			virtual void onRequest(Request& request) = 0;

		private:
			void handleCall(RpcEvent& rpc_event) override
			{
			}

			void handleRequest(RpcEvent& rpc_event) override
			{
				Request request;
				this->rpc_stream_rw->deserialize(request);

				// Grpc Message Debug by WuKunKun:
				if (UTSGrpcMessageDebugSubsystem* DebugSubsystem = UTSGrpcMessageDebugSubsystem::GetInstance())
				{
					// TODO: Add method to serialize?
					// rpc_event.rpc_stream()->method()
					DebugSubsystem->DebugRequest(&request);
				}

				invokeHandler(&RpcReactorUnaryBase::onRequest, *this, request);
			}
		};

		template <typename Response>
		class RpcReactorServerStreamingInterface : virtual public RpcReactorFinisher
		{
		public:
			virtual void write(const Response& response) = 0;
		};
	} // namespace detail
}
