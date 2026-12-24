#pragma once
#include "rpc_reactor_base.h"

namespace tongos
{
	template <typename Response>
	class RpcServerStreamingResponder
	{
	private:
		using Reactor = std::shared_ptr<detail::RpcReactorServerStreamingInterface<Response>>;

	public:
		RpcServerStreamingResponder(Reactor reactor): reactor_(std::move(reactor))
		{
		}

		RpcServerStreamingResponder(const RpcServerStreamingResponder&) = delete;

		RpcServerStreamingResponder(RpcServerStreamingResponder&& other): reactor_(std::move(other.reactor_))
		{
		}

		~RpcServerStreamingResponder()
		{
			if (reactor_)
			{
				reactor_->finish(ResponseStatus{grpc::StatusCode::ABORTED, "server didn't provide a status before leaving"});
			}
		}

		Reactor operator->()
		{
			return reactor_;
		}

	private:
		Reactor reactor_;
	};
} // namespace tongos
